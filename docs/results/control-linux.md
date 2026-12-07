# Control results: Linux, C++ only

- Chromium 159.0.8154.59, out/control (args in scripts/linux-build.sh), Docker ubuntu:22.04 on the desktop, built 2026-12-07.
- Build: 53881 steps in 16h47m (-j2, 2 GB VM; see scripts/linux-build.sh).
- Command: `components_unittests --gtest_filter='Apdu*:QueryParser*:*Snippet*'`
- Result: SUCCESS, all 20 tests passed.
- The filter is wider than Windows' `Snippets.*`, so it also ran TemplateURLTest.GetMarketingSnippet_Custom and
  FeedApiTest.DoNotRefreshIfSnippetsByDseDisabled. The 18 tests Windows ran all passed here too.

- ApduTest.TestDeserializeBasic (0 ms)
- ApduTest.TestDeserializeComplex (0 ms)
- ApduTest.TestDeserializeResponse (0 ms)
- ApduTest.TestSerializeCommand (0 ms)
- ApduTest.TestSerializeEdgeCases (0 ms)
- QueryParserTest.SimpleQueries (7 ms)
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
- TemplateURLTest.GetMarketingSnippet_Custom (0 ms)
- FeedApiTest.DoNotRefreshIfSnippetsByDseDisabled (17 ms)
