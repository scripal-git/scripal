#!/bin/bash

## Release Scripal: build, test, package, GitHub release, npm and MCP Registry
##
## usage:  ship/deployScripal.sh [--dry-run]       (from any directory, do NOT use sudo)
##
## before: 1. set VERSION in inc/definitions.hpp (e.g. 1.0.7), commit and push it to main
##         2. Windows files in ship/<version>/: scripal.exe  scripal.dll  scripal.lib  scripal-setup-<version>.exe
##            if they are missing, the script downloads them from a successful Windows build of this
##            or an earlier commit on main with the same src/, inc/, win/ and LICENSE, or builds them with
##            GitHub Actions (.github/workflows/windows-build.yml, the installer: win/installer/scripal.iss)
##
## release notes: ship/notes/<version>.md, if it exists (else "New version <version>")
## npm versions: +1 patch, unless the version in package.json is not on npm yet (set by hand, e.g. 0.2.0)
##
## the script then
##   - updates the download links (wrapper/js/install.js, docs/InstallPackage.md) and bumps the
##     npm package versions (scripal, scripal-mcp), before the build so the release files contain them
##   - builds the Linux binaries and packages (ship.sh) and runs the tests
##   - creates the release files in ship/<version>/:
##       deb/rpm packages, scripal-so-linux-x64.tar.xz, scripal-dll-win32-x64.tar.xz,
##       scripal-setup-<version>.exe (Windows installer), scripalWin.zip, scripalC.zip, scripalC++.zip, scripalCS.zip, scripalJava.zip,
##       scripalPython.zip, scripalJS.zip (only files tracked by git)
##   - commits the version changes and tags Scripal-<version>
##   - pushes main and the tag, creates the GitHub release with all files
##   - checks the npm package against the release, publishes scripal and scripal-mcp to npm
##     and scripal-mcp to the MCP Registry
## Every step that changes something outside this machine asks first.
## The script can be run again after an error: finished steps are detected and skipped.
##
## --dry-run: build, test and package only, nothing is committed, pushed or published; the version
##            changes are made for the build and undone at the end
##
## needs: cmake, fpm, rpmbuild (see ship.sh), zip, xz, node/npm, gh (GitHub CLI, logged in),
##        mcp-publisher

set -euo pipefail
umask 022

shipDir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
rootDir="$(dirname "$shipDir")"
dryRun=false
[ "${1:-}" = "--dry-run" ] && dryRun=true

info()    { printf '\n\033[1m==> %s\033[0m\n' "$*"; }
die()     { printf '\033[31merror: %s\033[0m\n' "$*" >&2; exit 1; }
confirm() { local a; read -r -p "$1 [y/N] " a; [ "$a" = "y" ] || [ "$a" = "Y" ] || die "stopped"; }
keep=""         # dry run: copies of the files the version bump changes, put back when the script ends
restoreBump() {
  [ -n "$keep" ] || return 0
  for f in "${bumpFiles[@]}"; do cp -p "$keep/$f" "$rootDir/$f"; done
  rm -rf "$keep"; keep=""
}

# ---------------------------------------------------------------- checks
[ "$(id -u)" -ne 0 ] || die "do not run with sudo"
for tool in git cmake zip xz tar node npm curl; do
  command -v "$tool" >/dev/null || die "$tool is missing"
done
if ! $dryRun; then
  command -v gh >/dev/null || die "GitHub CLI missing: sudo apt install gh, then gh auth login"
  gh auth status >/dev/null 2>&1 || die "GitHub CLI not logged in: gh auth login"
  command -v mcp-publisher >/dev/null || die "mcp-publisher missing, see https://github.com/modelcontextprotocol/registry"
fi

cd "$rootDir"
version=$(grep -Po '(?<=\bVERSION  = ")\d+(\.\d+)*' inc/definitions.hpp)
tag="Scripal-$version"
outDir="$shipDir/$version"
repo="scripal-git/scripal"
info "releasing Scripal $version ($tag)$($dryRun && echo ', dry run')"

[ "$(git branch --show-current)" = "main" ] || die "not on branch main"
git fetch -q origin
# files the release changes (version bump): uncommitted changes there are left over from a run that
# stopped before the release commit, the script continues with them
bumpFiles=(wrapper/js/install.js wrapper/js/package.json wrapper/mcp/package.json wrapper/mcp/package-lock.json
           wrapper/mcp/server.json docs/InstallPackage.md)
if [ -n "$(git status --porcelain --untracked-files=no -- . "${bumpFiles[@]/#/:!}")" ]; then
  $dryRun && echo "warning: uncommitted changes (allowed in a dry run)" || die "uncommitted changes, commit or stash them first"
fi
if [ "$(git rev-parse HEAD)" != "$(git rev-parse origin/main)" ]; then
  $dryRun && echo "warning: main is not in sync with origin/main" || die "main is not in sync with origin/main (pull or push first)"
fi

# ---------------------------------------------------------------- Windows files
winFiles=(scripal.exe scripal.dll scripal.lib "scripal-setup-$version.exe")
winComplete() { local f; for f in "${winFiles[@]}"; do [ -s "$outDir/$f" ] || return 1; done; }
# download the artifact of a Windows build into outDir (through a temporary folder: gh does not overwrite files)
winDownload() {
  local tmp; tmp="$(mktemp -d)"
  gh run download "$1" -R "$repo" -n scripal-windows-x64 -D "$tmp" || { rm -rf "$tmp"; return 1; }
  mkdir -p "$outDir" && cp -f "$tmp"/* "$outDir"/ && rm -rf "$tmp"
}
winMissing=false
runId=""
winComplete || winMissing=true
if $winMissing; then
  command -v gh >/dev/null && gh auth status >/dev/null 2>&1 || die "Windows files missing in $outDir, and GitHub CLI is not available to build them"
  head=$(git rev-parse HEAD)
  # reuse a successful Windows build of this commit or of an earlier commit on main, if nothing the
  # Windows files are built from (src, inc, win, LICENSE in the installer) has changed since;
  # GitHub keeps the artifact for 90 days
  while read -r id sha; do
    git merge-base --is-ancestor "$sha" "$head" 2>/dev/null || continue
    git diff --quiet "$sha" "$head" -- src inc win LICENSE || continue
    runId=$id; runSha=$sha; break
  done < <(gh run list -R "$repo" --workflow windows-build.yml --limit 50 --json databaseId,headSha,conclusion \
             --jq '.[] | select(.conclusion == "success") | "\(.databaseId) \(.headSha)"')
  if [ -n "$runId" ]; then
    info "using the Windows files of build $runId (commit ${runSha:0:7}, src/inc/win/LICENSE unchanged since) https://github.com/$repo/actions/runs/$runId"
    winDownload "$runId" || { echo "download failed, building them again"; runId=""; }
    # builds before the installer existed have only three files
    if [ -n "$runId" ] && ! winComplete; then echo "build $runId has no installer, building the Windows files again"; runId=""; fi
  fi
fi
if $winMissing && [ -z "$runId" ]; then
  [ "$(git rev-parse HEAD)" = "$(git rev-parse origin/main)" ] || die "Windows build needs the current commit on GitHub: push main first"
  confirm "Windows files missing in $outDir: build them with GitHub Actions (takes about 5 to 15 minutes)?"
  gh workflow run windows-build.yml -R "$repo" --ref main
  runId=""
  for _ in $(seq 24); do      # wait up to 2 minutes for the run to appear
    sleep 5
    runId=$(gh run list -R "$repo" --workflow windows-build.yml --branch main --event workflow_dispatch \
              --json databaseId,headSha,status --jq "[.[] | select(.headSha == \"$head\")][0].databaseId // empty")
    [ -n "$runId" ] && break
  done
  [ -n "$runId" ] || die "Windows build did not start, see https://github.com/$repo/actions"
  info "waiting for Windows build $runId (https://github.com/$repo/actions/runs/$runId)"
  gh run watch "$runId" -R "$repo" --exit-status --interval 30 >/dev/null \
    || die "Windows build failed, see: gh run view $runId -R $repo --log-failed"
  winDownload "$runId" || die "download of the Windows files of build $runId failed"
fi
for f in "${winFiles[@]}"; do
  [ -s "$outDir/$f" ] || die "Windows file missing: $outDir/$f"
done
strings "$outDir/scripal.dll" | grep -x "$version" >/dev/null || die "scripal.dll does not contain version $version, is it the right build?"

# ---------------------------------------------------------------- versions, links
# before the build: the packages and zip files contain wrapper/, they must get the new links and versions
jsPkg="$rootDir/wrapper/js/package.json"
mcpPkg="$rootDir/wrapper/mcp/package.json"
if grep -q "releases/download/$tag'" wrapper/js/install.js; then
  info "download links already point to $tag, skipping version bump"
else
  if $dryRun; then     # a dry run changes nothing: put the files back when the script ends
    keep=$(mktemp -d)
    for f in "${bumpFiles[@]}"; do mkdir -p "$keep/$(dirname "$f")"; cp -p "$f" "$keep/$f"; done
    trap restoreBump EXIT
  fi
  info "updating download links and npm package versions"
  oldTag=$(grep -Po "(?<=releases/download/)Scripal-[0-9.]+(?=')" wrapper/js/install.js)
  sed -i "s|releases/download/$oldTag'|releases/download/$tag'|" wrapper/js/install.js
  oldVersion="${oldTag#Scripal-}"
  sed -i "s|${oldVersion//./\\.}|$version|g" docs/InstallPackage.md
  # a version set by hand that is not on npm yet is kept (e.g. a minor version for new features), else +1 patch
  bumpPatch() {   # dir name
    local v published
    v=$(node -p "require('$1/package.json').version")
    published=$(npm view "$2" versions --json --prefer-online 2>/dev/null) || die "cannot read the versions of $2 from npm"
    if node -e 'process.exit(JSON.parse(process.argv[1]).includes(process.argv[2]) ? 0 : 1)' "$published" "$v"; then
      (cd "$1" && npm version patch --no-git-tag-version >/dev/null)
    else
      echo "$2 $v is not on npm yet, keeping it"
    fi
  }
  bumpPatch "$rootDir/wrapper/js" scripal
  jsVersion=$(node -p "require('$jsPkg').version")
  bumpPatch "$rootDir/wrapper/mcp" scripal-mcp
  node -e '
    const fs = require("fs");
    const [mcpPkg, serverJson, jsVersion] = process.argv.slice(1);
    const p = JSON.parse(fs.readFileSync(mcpPkg));
    p.dependencies.scripal = "^" + jsVersion;
    fs.writeFileSync(mcpPkg, JSON.stringify(p, null, 2) + "\n");
    const s = JSON.parse(fs.readFileSync(serverJson));
    s.version = p.version;
    for (const pk of s.packages || []) pk.version = p.version;
    fs.writeFileSync(serverJson, JSON.stringify(s, null, 2) + "\n");
  ' "$mcpPkg" "$rootDir/wrapper/mcp/server.json" "$jsVersion"
  git diff --stat -- "${bumpFiles[@]}"
fi

# ---------------------------------------------------------------- Linux build, packages, tests
info "building Linux binaries and packages"
"$shipDir/ship.sh"

info "running tests"
./scripal -e 2>&1 | grep "all results match" >/dev/null || die "examples failed (./scripal -e)"
./scripal -m 2>&1 | grep "all results match" >/dev/null || die "main tests failed (./scripal -m)"
if ./scripal --unittest=fixes 2>&1 | grep FAIL >/dev/null; then die "unit tests failed (./scripal --unittest=fixes)"; fi
git checkout -q -- test/ 2>/dev/null || true      # some tests write into test/
if [ -d wrapper/mcp/node_modules ]; then
  (cd wrapper/mcp && SCRIPAL_LIB="$rootDir/cmake-build/libscripal.so" node test/smoke.js >/dev/null) \
    || die "MCP tests failed (cd wrapper/mcp && npm test)"
else
  echo "skipping MCP tests: run npm install in wrapper/mcp to include them"
fi

# ---------------------------------------------------------------- release files
info "creating release files in $outDir"
cd "$outDir"
rm -f scripal-dll-win32-x64.tar.xz scripalWin.zip scripalC.zip scripalC++.zip scripalCS.zip \
      scripalJava.zip scripalPython.zip scripalJS.zip
tar -cJf scripal-dll-win32-x64.tar.xz --owner=0 --group=0 scripal.dll

stage="$(mktemp -d)"
trap 'rm -rf "$stage"; restoreBump' EXIT
cp scripal.exe scripal.dll scripal.lib "$stage"
(cd "$rootDir" && git ls-files -z -- inc test | xargs -0 cp --parents -t "$stage")
(cd "$stage" && zip -qr -X "$outDir/scripalWin.zip" .)

for pair in c:C c++:C++ cs:CS java:Java python:Python js:JS; do
  dir="${pair%%:*}"; name="${pair##*:}"
  (cd "$rootDir/wrapper/$dir" && git ls-files -z . | xargs -0 zip -q -X "$outDir/scripal$name.zip")
done
cd "$rootDir"

assets=(
  "scripal.ubuntu_${version}_amd64.deb" "scripal.debian_${version}_amd64.deb" "scripal.fedora.${version}.x86_64.rpm"
  scripal-so-linux-x64.tar.xz scripal-dll-win32-x64.tar.xz "scripal-setup-$version.exe" scripalWin.zip
  scripalC.zip scripalC++.zip scripalCS.zip scripalJava.zip scripalPython.zip scripalJS.zip
)
for a in "${assets[@]}"; do [ -s "$outDir/$a" ] || die "release file missing: $a"; done
ls -l "$outDir"

if $dryRun; then
  info "dry run finished: nothing was committed, pushed or published"
  exit 0
fi

# ---------------------------------------------------------------- commit, tag
if ! git diff --quiet -- "${bumpFiles[@]}"; then
  git diff --stat -- "${bumpFiles[@]}"
  confirm "commit these changes as 'Release $version'?"
  git add -- "${bumpFiles[@]}"
  git commit -q -m "Release $version"
fi
jsVersion=$(node -p "require('$jsPkg').version")
mcpVersion=$(node -p "require('$mcpPkg').version")
echo "npm: scripal $jsVersion, scripal-mcp $mcpVersion"

if git rev-parse -q --verify "refs/tags/$tag" >/dev/null; then
  echo "tag $tag exists"
else
  git tag -a "$tag" -m "Scripal $version"
fi

if [ "$(git rev-parse HEAD)" != "$(git rev-parse origin/main)" ] || ! git ls-remote --exit-code --tags origin "$tag" >/dev/null; then
  confirm "push main and tag $tag to GitHub?"
  git push origin main
  git push origin "$tag"
fi

# ---------------------------------------------------------------- GitHub release
files=(); for a in "${assets[@]}"; do files+=("$outDir/$a"); done
if gh release view "$tag" -R "$repo" >/dev/null 2>&1; then
  confirm "release $tag exists, upload (and replace) the ${#assets[@]} files?"
  gh release upload "$tag" -R "$repo" --clobber "${files[@]}"
else
  confirm "create GitHub release $tag with ${#assets[@]} files?"
  # release notes: ship/notes/<version>.md if there is one
  notes=(--notes "New version $version")
  [ -s "$shipDir/notes/$version.md" ] && notes=(--notes-file "$shipDir/notes/$version.md")
  gh release create "$tag" -R "$repo" --verify-tag --title "Scripal Version $version" "${notes[@]}" "${files[@]}"
fi

info "checking the release downloads"
base="https://github.com/$repo/releases/download/$tag"
for a in scripal-so-linux-x64.tar.xz scripal-dll-win32-x64.tar.xz; do
  tmp="$stage/check-$a"
  curl -sfL -o "$tmp" "$base/$a" || die "cannot download $base/$a"
  cmp -s "$tmp" "$outDir/$a" || die "$a in the release differs from $outDir/$a"
done

info "checking the download links in docs/InstallPackage.md"
links=$(grep -oE 'https://github\.com/[^])[:space:]]+' docs/InstallPackage.md | sort -u)
[ -n "$links" ] || die "no download links found in docs/InstallPackage.md"
stale=$(grep -oE 'releases/download/[^/]+/' docs/InstallPackage.md | sort -u | grep -v "releases/download/$tag/" || true)
[ -z "$stale" ] || die "docs/InstallPackage.md still links to another release: $stale"
for a in "${assets[@]}"; do
  case "$a" in scripal-so-linux-x64.tar.xz|scripal-dll-win32-x64.tar.xz) continue ;; esac
  grep -F "$base/$a" docs/InstallPackage.md >/dev/null || die "docs/InstallPackage.md has no link to $a"
done
for u in $links; do
  code=$(curl -s -o /dev/null -L -w '%{http_code}' "$u")
  [ "$code" = 200 ] || die "link in docs/InstallPackage.md returns $code: $u"
done
echo "all $(wc -w <<<"$links") links return 200"

# ---------------------------------------------------------------- npm
npmPublished() { npm view "$1@$2" version --prefer-online >/dev/null 2>&1; }

npmPublish() {   # dir name version
  if npmPublished "$2" "$3"; then echo "$2 $3 is already on npm"; return; fi
  npm whoami >/dev/null 2>&1 || { info "npm login"; npm login; }
  confirm "publish $2 $3 to npm?"
  local otp
  read -r -p "npm one-time password (empty if you use none): " otp
  (cd "$1" && npm publish ${otp:+--otp="$otp"})
  info "waiting until $2 $3 is visible on npm"
  for _ in $(seq 60); do npmPublished "$2" "$3" && return; sleep 15; done
  die "$2 $3 did not appear on npm within 15 minutes, run the script again later"
}

info "checking the scripal npm package against the release"
check="$stage/npmcheck"
mkdir -p "$check/app"
(cd wrapper/js && npm pack --pack-destination "$check" >/dev/null 2>&1)
(cd "$check/app" && npm init -y >/dev/null && npm install --no-audit --no-fund "$check/scripal-$jsVersion.tgz" >/dev/null 2>&1) \
  || die "installing the packed scripal package failed"
cmp -s "$check/app/node_modules/scripal/libscripal.so" cmake-build/libscripal.so \
  || die "the scripal npm package did not download the library of this release"

npmPublish "$rootDir/wrapper/js" scripal "$jsVersion"

# the lock file can only point to the new scripal version once it is on npm (npm ci in the Windows workflow needs it)
(cd wrapper/mcp && npm install --package-lock-only --ignore-scripts --no-audit --no-fund >/dev/null) \
  || die "updating wrapper/mcp/package-lock.json failed"
if ! git diff --quiet -- wrapper/mcp/package-lock.json; then
  confirm "commit and push wrapper/mcp/package-lock.json (scripal $jsVersion)?"
  git add wrapper/mcp/package-lock.json
  git commit -q -m "scripal-mcp lock file: scripal $jsVersion"
  git push -q origin main
fi

npmPublish "$rootDir/wrapper/mcp" scripal-mcp "$mcpVersion"

# ---------------------------------------------------------------- MCP Registry
info "MCP Registry"
mcpName=$(node -p "require('$mcpPkg').mcpName")
if curl -s "https://registry.modelcontextprotocol.io/v0/servers?search=$mcpName" | grep "\"version\": *\"$mcpVersion\"" >/dev/null; then
  echo "$mcpName $mcpVersion is already in the MCP Registry"
else
  confirm "publish $mcpName $mcpVersion to the MCP Registry?"
  (cd wrapper/mcp && mcp-publisher publish) || {
    info "logging in to the MCP Registry"
    (cd wrapper/mcp && mcp-publisher login github && mcp-publisher publish)
  }
fi

info "Scripal $version released: https://github.com/$repo/releases/tag/$tag"
echo "npm: scripal $jsVersion, scripal-mcp $mcpVersion"
