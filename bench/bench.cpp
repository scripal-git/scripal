// Scripal vs. regex speed benchmark (in memory)
//
// Runs every task of tasks.tsv on one text file with Scripal and with regex engines
// (PCRE2 with JIT, PCRE2 interpreter, Boost.Regex, std::regex) and compares
// the matches of every regex engine with Scripal's (same start and end).
//
// usage: bench corpus.txt [--tasks tasks.tsv] [--runs 5] [--only name,name] [--no-std] [--csv out.csv]

#include "scripalLib.hpp"

#define PCRE2_CODE_UNIT_WIDTH 8
#include <pcre2.h>
#include <boost/regex.hpp>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

struct Task {
  std::string name, kind, scripal, regex;
  double similarity = 0.8;
};

struct Hit {
  std::size_t begin, end;   // end inclusive, byte positions
  bool operator==(const Hit &o) const { return begin == o.begin && end == o.end; }
};

struct RunResult {
  bool ran = false;
  std::string note;          // why not run / error
  double ms = 0;             // median time
  std::vector<Hit> hits;
};

static std::vector<std::string> split(const std::string &s, char sep) {
  std::vector<std::string> out;
  std::string cur;
  std::istringstream in(s);
  while (std::getline(in, cur, sep)) out.push_back(cur);
  return out;
}

static std::vector<Task> loadTasks(const std::string &path) {
  std::ifstream in(path);
  if (!in) throw std::runtime_error("cannot read " + path);
  std::vector<Task> tasks;
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty() || line[0] == '#') continue;
    auto f = split(line, '\t');
    if (f.size() < 4) throw std::runtime_error("bad task line: " + line);
    Task t;
    t.name = f[0];
    t.kind = f[1];
    if (t.kind == "nearest") {
      t.scripal = f[2];
      t.similarity = std::stod(f[3]);
      t.regex = f.size() > 4 ? f[4] : "-";
    } else {
      t.scripal = f[2];
      t.regex = f[3];
    }
    tasks.push_back(t);
  }
  return tasks;
}

// run fn `runs` times (plus one warm-up), return median ms
static double timeIt(int runs, const std::function<void()> &fn) {
  fn();
  std::vector<double> t;
  for (int i = 0; i < runs; ++i) {
    auto a = std::chrono::steady_clock::now();
    fn();
    auto b = std::chrono::steady_clock::now();
    t.push_back(std::chrono::duration<double, std::milli>(b - a).count());
  }
  std::sort(t.begin(), t.end());
  return t[t.size() / 2];
}

// ---------------------------------------------------------------- Scripal
static RunResult runScripal(const Task &task, const std::string &text, int runs) {
  RunResult r;
  Scripal::errorMsg.clear();
  Scripal::TFScripal *obj = (task.kind == "nearest")
      ? new Scripal::TFScripal(task.scripal, task.similarity, Scripal::MATCH_NEAREST)
      : new Scripal::TFScripal(task.scripal);
  if (!Scripal::errorMsg.empty()) {
    r.note = "compile error: " + Scripal::errorMsg;
    delete obj;
    return r;
  }
  r.ms = timeIt(runs, [&] { obj->match(text); });
  for (std::size_t i = 0; i < obj->results.size(); ++i)
    r.hits.push_back({obj->results.positions[i][0], obj->results.positions[i][1]});
  r.ran = true;
  delete obj;
  return r;
}

// ---------------------------------------------------------------- PCRE2
static RunResult runPcre2(const Task &task, const std::string &text, int runs, bool jit) {
  RunResult r;
  int err;
  PCRE2_SIZE errOff;
  pcre2_code *re = pcre2_compile((PCRE2_SPTR)task.regex.c_str(), PCRE2_ZERO_TERMINATED, 0, &err, &errOff, nullptr);
  if (!re) {
    PCRE2_UCHAR buf[256];
    pcre2_get_error_message(err, buf, sizeof(buf));
    r.note = std::string("compile error: ") + (char *)buf;
    return r;
  }
  if (jit && pcre2_jit_compile(re, PCRE2_JIT_COMPLETE) != 0) {
    r.note = "JIT not available";
    pcre2_code_free(re);
    return r;
  }
  pcre2_match_data *md = pcre2_match_data_create_from_pattern(re, nullptr);
  auto subject = (PCRE2_SPTR)text.data();
  std::size_t len = text.size();
  std::vector<Hit> hits;
  auto run = [&] {
    hits.clear();
    PCRE2_SIZE off = 0;
    while (off <= len) {
      int rc = jit ? pcre2_jit_match(re, subject, len, off, 0, md, nullptr)
                   : pcre2_match(re, subject, len, off, 0, md, nullptr);
      if (rc < 0) break;
      PCRE2_SIZE *ov = pcre2_get_ovector_pointer(md);
      if (ov[1] == ov[0]) { off = ov[1] + 1; continue; }   // ignore empty matches
      hits.push_back({ov[0], ov[1] - 1});
      off = ov[1];
    }
  };
  r.ms = timeIt(runs, run);
  r.hits = hits;
  r.ran = true;
  pcre2_match_data_free(md);
  pcre2_code_free(re);
  return r;
}

// ---------------------------------------------------------------- Boost.Regex
static RunResult runBoost(const Task &task, const std::string &text, int runs) {
  RunResult r;
  boost::regex re;
  try {
    re.assign(task.regex, boost::regex::perl);
  } catch (const std::exception &e) {
    r.note = std::string("compile error: ") + e.what();
    return r;
  }
  std::vector<Hit> hits;
  try {
    r.ms = timeIt(runs, [&] {
      hits.clear();
      for (boost::sregex_iterator it(text.begin(), text.end(), re), end; it != end; ++it)
        if (it->length(std::size_t(0)) > 0)
          hits.push_back({(std::size_t)it->position(std::size_t(0)), (std::size_t)(it->position(std::size_t(0)) + it->length(std::size_t(0)) - 1)});
    });
  } catch (const std::exception &e) {
    r.note = std::string("run error: ") + e.what();
    return r;
  }
  r.hits = hits;
  r.ran = true;
  return r;
}

// ---------------------------------------------------------------- std::regex
static RunResult runStd(const Task &task, const std::string &text, int runs) {
  RunResult r;
  std::string pat = task.regex;
  auto flags = std::regex::ECMAScript | std::regex::optimize;
  if (pat.rfind("(?i)", 0) == 0) {
    pat = pat.substr(4);
    flags |= std::regex::icase;
  }
  if (pat.find("(?<") != std::string::npos || pat.find("*+") != std::string::npos || pat.find("?+") != std::string::npos) {
    r.note = "no lookbehind/possessive";
    return r;
  }
  std::regex re;
  try {
    re.assign(pat, flags);
  } catch (const std::exception &e) {
    r.note = std::string("compile error: ") + e.what();
    return r;
  }
  std::vector<Hit> hits;
  try {
    r.ms = timeIt(runs, [&] {
      hits.clear();
      for (std::sregex_iterator it(text.begin(), text.end(), re), end; it != end; ++it)
        if (it->length(0) > 0)
          hits.push_back({(std::size_t)it->position(0), (std::size_t)(it->position(0) + it->length(0) - 1)});
    });
  } catch (const std::exception &e) {
    r.note = std::string("run error: ") + e.what();
    return r;
  }
  r.hits = hits;
  r.ran = true;
  return r;
}

// compare regex hits with Scripal's: "ok" or a short description of the first difference
static std::string compare(const std::vector<Hit> &ref, const std::vector<Hit> &got, const std::string &text) {
  if (ref == got) return "ok";
  std::size_t i = 0;
  while (i < ref.size() && i < got.size() && ref[i] == got[i]) ++i;
  auto show = [&](const std::vector<Hit> &v) {
    if (i >= v.size()) return std::string("(none)");
    const Hit &h = v[i];
    return "'" + text.substr(h.begin, h.end - h.begin + 1) + "'@" + std::to_string(h.begin);
  };
  return "DIFF #" + std::to_string(i) + " scripal " + show(ref) + " regex " + show(got);
}

int main(int argc, char **argv) {
  // default: tasks.tsv next to the program
  std::string self = argv[0];
  std::string corpus, tasksPath = (self.find('/') != std::string::npos ? self.substr(0, self.rfind('/') + 1) : "") + "tasks.tsv";
  std::string csvPath, only;
  int runs = 5;
  bool withStd = true;
  for (int i = 1; i < argc; ++i) {
    std::string a = argv[i];
    if (a == "--tasks" && i + 1 < argc) tasksPath = argv[++i];
    else if (a == "--runs" && i + 1 < argc) runs = std::max(1, std::stoi(argv[++i]));
    else if (a == "--csv" && i + 1 < argc) csvPath = argv[++i];
    else if (a == "--only" && i + 1 < argc) only = argv[++i];
    else if (a == "--no-std") withStd = false;
    else if (a[0] != '-') corpus = a;
    else { std::cerr << "unknown option " << a << "\n"; return 2; }
  }
  if (corpus.empty()) {
    std::cerr << "usage: bench corpus.txt [--tasks tasks.tsv] [--runs 5] [--only name,name] [--no-std] [--csv out.csv]\n";
    return 2;
  }

  std::ifstream in(corpus, std::ios::binary);
  if (!in) { std::cerr << "cannot read " << corpus << "\n"; return 2; }
  std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  double mb = text.size() / (1024.0 * 1024.0);

  Scripal::initLibrary("", Scripal::ENC_UTF8);
  Scripal::initLog("buffer");
  Scripal::config.fromJSON("{ \"debugRun\": \"false\", \"debugComp\": \"false\" }");

  auto tasks = loadTasks(tasksPath);
  std::vector<std::string> onlyNames = only.empty() ? std::vector<std::string>{} : split(only, ',');

  std::ofstream csv;
  if (!csvPath.empty()) {
    csv.open(csvPath);
    csv << "task,engine,ms,mb_per_s,matches,check\n";
  }

  std::cout << "corpus: " << corpus << " (" << std::fixed << std::setprecision(1) << mb << " MB), "
            << runs << " runs per engine, median, Scripal " << Scripal::VERSION << "\n\n";
  std::cout << std::left << std::setw(20) << "task" << std::setw(12) << "engine" << std::right
            << std::setw(10) << "ms" << std::setw(10) << "MB/s" << std::setw(10) << "matches" << "  vs. Scripal\n";
  std::cout << std::string(80, '-') << "\n";

  int diffs = 0;
  for (const auto &task : tasks) {
    if (!onlyNames.empty() && std::find(onlyNames.begin(), onlyNames.end(), task.name) == onlyNames.end()) continue;

    std::vector<std::pair<std::string, RunResult>> results;
    results.emplace_back("scripal", runScripal(task, text, runs));
    if (task.regex != "-") {
      results.emplace_back("pcre2-jit", runPcre2(task, text, runs, true));
      results.emplace_back("pcre2", runPcre2(task, text, runs, false));
      results.emplace_back("boost", runBoost(task, text, runs));
      if (withStd) results.emplace_back("std::regex", runStd(task, text, runs));
    }

    const auto &ref = results[0].second;
    for (const auto &[engine, r] : results) {
      std::string check = "-";
      if (engine != "scripal" && r.ran && ref.ran) {
        check = compare(ref.hits, r.hits, text);
        if (check != "ok") ++diffs;
      }
      std::cout << std::left << std::setw(20) << task.name << std::setw(12) << engine << std::right;
      if (r.ran) {
        std::cout << std::setw(10) << std::setprecision(1) << r.ms << std::setw(10) << std::setprecision(0)
                  << (mb / (r.ms / 1000.0)) << std::setw(10) << r.hits.size() << "  " << check << "\n";
        if (csv) csv << task.name << "," << engine << "," << r.ms << "," << (mb / (r.ms / 1000.0)) << ","
                     << r.hits.size() << ",\"" << check << "\"\n";
      } else {
        std::cout << "  skipped: " << r.note << "\n";
        if (csv) csv << task.name << "," << engine << ",,,,\"" << r.note << "\"\n";
      }
    }
    std::cout << "\n";
  }
  if (diffs) std::cout << diffs << " engine results differ from Scripal (see DIFF)\n";
  return diffs ? 1 : 0;
}
