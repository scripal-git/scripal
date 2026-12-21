// Checks the C# wrapper (wrapper/cs/ScripalWrapper/ScripalWrapper.cs) against a built scripal.dll.
// usage: dotnet run -c Release --project .github/scripts/cs-check -- <folder containing scripal.dll>
using System;
using System.Diagnostics;
using System.Text;
using ScripalWrapper;

int failed = 0;
void Check(string name, Action fn)
{
    try { fn(); Console.WriteLine($"ok   {name}"); }
    catch (Exception e) { failed++; Console.WriteLine($"FAIL {name}: {e.Message}"); }
}
void Equal<T>(T want, T got, string what)
{
    if (!Equals(want, got)) throw new Exception($"{what}: expected {want}, got {got}");
}

Scripal.baseInit(args.Length > 0 ? args[0] : Environment.CurrentDirectory);
Scripal.libInit("", Scripal.ENC_UTF8);

Check("number range with prefix and byte positions (UTF-8)", () =>
{
    using var o = new TFScripal("source", "matchEnd find( 'ATX-' int[103,206] ); loop");
    o.match("Größe ATX-103 ATX-999 ATX-206");
    Equal("ATX-103,ATX-206", string.Join(",", o.results.text), "results");
    Equal("8-14,24-30", string.Join(",", o.results.positions.ConvertAll(p => $"{p[0]}-{p[1]}")), "positions");
});

Check("fuzzy search with ratings", () =>
{
    using var o = new TFScripal("nearest", "acknowledgement", 0.6);
    o.match("we got an acknowledgment and an aknowledgement");
    Equal("acknowledgment,aknowledgement", string.Join(",", o.results.text), "results");
    foreach (double r in o.results.ratings) if (r <= 0.6 || r >= 1) throw new Exception($"rating {r}");
});

Check("pattern error is thrown", () =>
{
    try { new TFScripal("source", "matchEnd find( int[1,"); }
    catch (ArgumentException e) { if (!e.Message.Contains("->>>")) throw new Exception(e.Message); Scripal.clearErr(); return; }
    throw new Exception("no error");
});

Check("Dispose twice does not delete another object", () =>
{
    var a = new TFScripal("source", "matchEnd find( int[1,9] ); loop");
    a.Dispose();
    using var b = new TFScripal("source", "matchEnd find( int[1,9] ); loop");   // may get a's id
    a.Dispose();
    b.match("1 x 2");
    Equal(2, b.results.text.Count, "results of b");
});

Check("objects deleted in any order", () =>
{
    var a = new TFScripal("source", "matchEnd find( int[1,9] ); loop");
    var b = new TFScripal("source", "matchEnd find( int[1,9] ); loop");
    b.Dispose();
    a.Dispose();   // deleteObj used to check the newest id instead of the given one
    using var c = new TFScripal("source", "matchEnd find( int[1,9] ); loop");
    c.match("3");
    Equal(1, c.results.text.Count, "results of c");
});

Check("many hits: fast, no memory growth", () =>
{
    var sb = new StringBuilder();
    for (int i = 0; i < 20000; i++) sb.Append($"value {380 + i % 1000} ms, ");
    string text = sb.ToString();
    long Rss() { GC.Collect(); GC.WaitForPendingFinalizers(); return Process.GetCurrentProcess().PrivateMemorySize64 / 1000000; }
    for (int k = 0; k < 5; k++) { using var w = new TFScripal("source", "matchEnd find( int[380,1400] ); loop"); w.match(text); }
    long before = Rss();
    var sw = Stopwatch.StartNew();
    int hits = 0;
    for (int k = 0; k < 30; k++)
    {
        using var o = new TFScripal("source", "matchEnd find( int[380,1400] ); loop");
        o.match(text);
        hits = o.results.text.Count;
    }
    long growth = Rss() - before;
    Console.WriteLine($"     {hits} hits per call, 30 calls in {sw.Elapsed.TotalSeconds:F1} s, memory growth {growth} MB");
    Equal(20000, hits, "hits");
    if (sw.Elapsed.TotalSeconds > 60) throw new Exception($"too slow: {sw.Elapsed.TotalSeconds:F1} s");
    if (growth > 100) throw new Exception($"memory grew by {growth} MB");
});

Console.WriteLine(failed > 0 ? $"\n{failed} check(s) failed" : "\nall C# wrapper checks passed");
return failed > 0 ? 1 : 0;
