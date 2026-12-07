# Control results: Windows, C++ only

- Chromium 159.0.8154.59 (feb46ee808), out/control (args in scripts/build.cmd), built 2026-12-07.
- Command: `components_unittests --gtest_filter=Apdu*:QueryParser*:Snippets.* --test-launcher-jobs=2`
- Result: SUCCESS, all 18 tests passed.
- Tests must run at normal priority: Chromium's test suite aborts in a backgrounded process
  (`Check failed: !IsProcessBackgrounded()`, base/test/test_suite.cc:254), so they are not run through lab-run.ps1.

- ApduTest.TestDeserializeBasic (0 ms)
- ApduTest.TestDeserializeComplex (0 ms)
- ApduTest.TestDeserializeResponse (0 ms)
- ApduTest.TestSerializeCommand (0 ms)
- ApduTest.TestSerializeEdgeCases (0 ms)
- QueryParserTest.SimpleQueries (3 ms)
- QueryParserTest.Quoted (0 ms)
- QueryParserTest.Apostrophes (0 ms)
- QueryParserTest.SpecialChars (0 ms)
- QueryParserTest.NumWords (0 ms)
- QueryParserTest.ParseQueryNodesAndMatch (0 ms)
- QueryParserTest.ParseQueryWords (0 ms)
- QueryParserTest.ParseQueryNodesAndMatchExact (0 ms)
- Snippets.SimpleQuery (0 ms)
- Snippets.NearbyWords (0 ms)
- Snippets.UTF8 (0 ms)
- Snippets.ThaiUTF8 (0 ms)
- Snippets.ExtractMatchPositions (0 ms)
