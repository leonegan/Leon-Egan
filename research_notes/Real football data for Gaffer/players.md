# Real football PLAYER data sources for a hobby browser football-management game (as of Dec 2026)

Research method note: Web search worked, but these hosts could not be fetched from the research environment: api-football.com, sportmonks.com, football-data.org and footballmanager.com. So pricing and terms for those providers come from search snippets and third-party comparison pages, not from the official pages. Verify them directly before relying on them.

## What open or free player datasets exist, under what licence, and can they be redistributed in a game?

### Takeaway
Wikidata (CC0) and openfootball (public domain) are the only sources found that clearly allow free reuse and redistribution, but neither has ratings, wages or market values. Wikidata gives names, birth dates, nationalities, positions and club history. Everything richer is either restricted to research use (StatsBomb), lost its advanced stats (FBref, January 2026), scraped against the source's terms (Kaggle FIFA/EA FC and Transfermarkt datasets), or a paid API whose terms tie the data to an active subscription.

### Cited Findings
**Wikidata**
- All structured data in Wikidata's main, property and lexeme namespaces is under CC0 (public domain). Other text is CC-BY-SA 4.0. — [Wikidata:Licensing](https://www.wikidata.org/wiki/Wikidata:Licensing)
- Contributors apply CC0 to their edits as a term of use. One Meta essay calls CC0 a pragmatic choice that gives the widest latitude for reuse, including for-profit reuse. — [Wikidata:Licensing](https://www.wikidata.org/wiki/Wikidata:Licensing); [Meta: On CC0](https://meta.wikimedia.org/wiki/User:Amgine/On_CC0)
- Players are items of class "association football player" (Q937857) and can be pulled with SPARQL, e.g. `?item wdt:P31 wd:Q937857`. — [Wikidata Q937857](https://www.wikidata.org/wiki/Q937857?uselang=qu); [Wikidata SPARQL examples](https://www.wikidata.org/wiki/Wikidata:SPARQL_query_service/queries)
- Coverage is uneven. In one regional Wikidata report, 896 of the 1,086 New Zealand footballer items (82.5%) had the field being measured, so fields are not complete even for listed players. — [Wikidata NZ people report](https://www.wikidata.org/wiki/Wikidata:WikiProject_New_Zealand/Reports/People)

**openfootball / football.db**
- Describes itself as a "free and open public domain football database & schema". The England repo dedicates its schema, data and scripts to the public domain. — [openfootball/clubs](https://github.com/openfootball/clubs); [openfootball/england](https://www.github.com/openfootball/england)
- It mainly holds fixtures, results, clubs and leagues. A `players` repo exists, but third-party listings describe it only as goalkeepers/defenders/midfielders/forwards, and its scope looks small. — [openfootball players (relatedrepos)](https://relatedrepos.com/gh/openfootball/players); [openfootball.github.io](https://openfootball.github.io)

**StatsBomb Open Data**
- Free "for research projects and genuine interest in football analytics". Anyone who publishes or distributes work based on it must credit StatsBomb and use its logo. The licence is a separate LICENSE.pdf, and the README does not mention commercial use. — [statsbomb/open-data README](https://github.com/statsbomb/open-data)
- It contains event data, lineups and some 360 data for selected competitions and seasons (competitions.json, matches, events, lineups). There are no ratings, contracts, wages or values. — [statsbomb/open-data](https://github.com/statsbomb/open-data)

**FBref (Sports Reference) / Opta**
- FBref removed its advanced (Opta) statistics, such as xG and progressive passing, on 20 January 2026 after a dispute with Opta / Stats Perform. Basic scores, tables and goals remain. — [Awful Announcing](https://awfulannouncing.com/soccer/sports-reference-pulls-advanced-data-agreement-violation-dispute.html); [The IX](https://www.theixsports.com/the-ix-soccer/fbrefs-loss-advanced-stats-womens-soccer-data-accessibility/)
- Women's football coverage was hit hardest, and no replacement provider had been confirmed in the sources found. One outlet's claim that Opta cited AI scraping of FBref as a reason is speculation. — [The IX](https://www.theixsports.com/the-ix-soccer/fbrefs-loss-advanced-stats-womens-soccer-data-accessibility/); [Awful Announcing](https://awfulannouncing.com/soccer/sports-reference-pulls-advanced-data-agreement-violation-dispute.html)
- Commentators point to Understat (xG for the top European leagues) and paid APIs as alternatives. — [TheStatsAPI blog (vendor)](https://www.thestatsapi.com/blog/best-football-statistics-websites)

**Kaggle EA FC / FIFA datasets (sofifa- or EA-scraped)**
- The FC 24 "complete player dataset" was scraped from sofifa.com. A mirror labels it "CC0: Public Domain", but that label is the uploader's claim, not a grant from EA or sofifa. — [DagsHub mirror](https://dagshub.com/Ln11211/ea-sports-fc-24-complete-player-dataset); [Baselight listing](https://baselight.app/u/kaggle/dataset/stefanoleone992_ea_sports_fc_24_complete_player_dataset)
- An FC 25 dataset (nyagami) was built by scraping EA's own ratings website. — [Baselight listing](https://baselight.app/u/kaggle/dataset/nyagami_ea_sports_fc_25_database_ratings_and_stats)
- EA itself publishes FC 26 ratings on ea.com, including a page of Republic of Ireland players. — [EA FC 26 Ireland ratings](https://www.ea.com/en/games/ea-sports-fc/ratings/nations-ratings/republic-of-ireland/25)

**Transfermarkt and derived datasets**
- dcaribou/transfermarkt-datasets "extracts, prepares and publishes" Transfermarkt data using its companion transfermarkt-scraper. Market values, transfers and appearances are its main draw. — [transfermarkt-datasets](https://github.com/dcaribou/transfermarkt-datasets); [transfermarkt-scraper](https://github.com/dcaribou/transfermarkt-scraper)
- Transfermarkt's terms reportedly ban redistributing its data without written consent and ban commercial re-marketing ("Eine kommerzielle Weitervermarktung des Inhalts ist untersagt"). The source is a 2018 R mailing-list thread, so it is old and secondhand. — [R-pkg-devel 2018](https://stat.ethz.ch/pipermail/r-package-devel/2018q1/002405.html)
- The soccerdata FAQ says web scraping is not per se prohibited in the EU but data-mining tools are legally risky, breaching a site's terms is a separate risk, and you should check robots.txt and get a licence where possible. — [soccerdata FAQ](https://soccerdata.readthedocs.io/en/stable/_sources/faq.rst.txt)

**football-data.org**
- Free tier: €0, 12 competitions, 10 calls/minute, fixtures and tables, delayed scores. The API returns teams and squads, but one source says the free tier has "no player stats". — [europeanpurpose.com](https://europeanpurpose.com/tool/football-data-org); [TheStatsAPI blog (vendor)](https://www.thestatsapi.com/blog/football-data-org-free-tier-limits-2026)
- Its terms say that after you cancel, you cannot keep using data obtained through the API, including squad data. Retaining or redistributing a snapshot inside a game is therefore not allowed. — [football-data.org terms](https://api.football-data.org/register)

**API-Football / Sportmonks** (pricing is covered in the paid-API question below)
- API-Football's terms are at api-football.com/terms but could not be fetched. Redistribution terms are unverified. — [API-Football terms](https://www.api-football.com/terms)

### Inferences
- The only legally clean base layer that can be bundled and redistributed is Wikidata (CC0) plus openfootball (public domain). They supply identity data (name, date of birth, nationality, position, current and past clubs), not ability, wages or values. Ratings, potential, wages and values would have to be generated by the game itself.
- Paid APIs fit a model where the server fetches data live and shows it to users while a subscription is active. They do not fit a model of shipping a static database in a downloadable game, since football-data.org's terms explicitly forbid keeping the data after cancelling.
- Kaggle EA FC datasets and Transfermarkt-derived values carry the highest risk. The original rights holders (EA, sofifa, Transfermarkt) have not granted redistribution rights, and an uploader's CC0 label does not change that. This applies even to a free hobby game.

### Gaps
- The exact text of StatsBomb's LICENSE.pdf on commercial use and redistribution was not read.
- The licence files of the dcaribou repos and Transfermarkt's current (2026) terms were not verified.
- API-Football's and Sportmonks' terms on redistribution and caching were not read (fetch was blocked).
- No current total count of Q937857 items in Wikidata was found. Running the SPARQL count query would give one.

## How do Football Manager and EA FC build their ratings, and can their databases be reused legally?

### Takeaway
Both rely on large networks of human scouts or reviewers, plus editors, and both treat the resulting database as their own proprietary product, built under licences and privacy notices. No source found suggests anyone else may reuse it. Expected answer confirmed: do not reuse FM or EA data.

### Cited Findings
- FM's research network is organised as Head Researchers overseeing Assistant Researchers. Some work professionally in football and others are fans. Press usually quotes 1,300+ researchers, while the official FM site says "more than 1,000". — [FourFourTwo](https://www.fourfourtwo.com/features/whats-it-scout-football-manager-a-sports-interactive-expert-reveals-all); [ESPN](https://global.espn.com/football/story/_/id/37608967/football-manager-2021-find-next-messi-club-scouts-use-it); [footballmanager.com](https://www.footballmanager.com/node/369)
- The FM database (past and present players) held about 925,000 players per ESPN (article roughly 2020–21, older info), up from 799,643 at end-2018 and 651,184 in 2014. — [ESPN](https://global.espn.com/football/story/_/id/37608967/football-manager-2021-find-next-messi-club-scouts-use-it); [FM blog](https://www.footballmanagerblog.org/2020/01/top-leagues-are-using-fm-for-scouting.html); [TechRadar](https://techradar.com/news/gaming/how-the-football-manager-video-game-became-a-real-life-football-manager-1321062)
- In 2014 the FM database was licensed to Prozone for professional club scouting, showing SI treats it as a commercial asset. — [PC Gamer](https://www.pcgamer.com/uk/football-manager-player-database-to-be-used-by-real-world-clubs); [GodisaGeek](https://www.godisageek.com/2014/08/football-managers-database-professional-clubs-scouting)
- SEGA has a "Privacy Policy for Professionals". It says the Database "comprises data compiled from and using or representing real-life Football Professionals… to simulate real-world football performance", that personal data is "shared with our customers when they access and use our Products", and that it is retained "for the duration of the commercial lifetime of our Products". Use of products is governed by SEGA's EULA. — [SEGA Privacy Policy for Professionals](https://www.footballmanager.com/privacy-policy-professionals); [SEGA Privacy Hub](https://privacy.sega.com/ar/node/265)
- EA's process (FIFA 17-era descriptions, so older info): volunteer "Data Reviewers" (coaches, scouts, season-ticket holders) submit attribute judgements. Paid Data Editors finalise them. There were about 300 data fields and 35 attribute categories per player. The overall rating is a position-weighted sum of attributes, with an international-reputation bonus. — [ESPN](https://global.espn.com/football/story/_/id/37456940/fifa-17-player-ratings-system-blends-advanced-stats-subjective-scouting); [PC Gamer](https://pcgamer.com/fifa-17-player-rating-allocation-is-more-complicated-than-you-might-think); [Goal](https://www.goal.com/en/news/fifa-player-ratings-explained-how-are-the-card-number-stats/1hszd2fgr7wgf1n2b2yjdpgynu)
- Since FC 24, EA has run the "EA SPORTS FC Data Collective", which takes community suggestions on attributes and appearance. — [VideoGamer](https://www.videogamer.com/news/ea-fc-24-have-your-say-on-player-ratings)
- EA FC 25 had "over 19,000 fully licensed players" across men's and women's football. — [EA FC 25 Authenticity](https://ea.com/games/ea-sports-fc/fc-25/news/authenticity)
- Player image rights for games are licensed collectively. FIFPro gets image rights through player unions in nearly 60 countries and licenses them to EA and other publishers. Zlatan Ibrahimović publicly disputed this in November 2020. Reports say FM relies less on FIFPro licensing and more on partnerships with players and clubs. — [Push Square](https://www.pushsquare.com/news/2020/11/fifa_21_rights_row_rumbles_on_as_fifpro_agents_weigh_in); [Lewis Silkin](https://sportsinsights.lewissilkin.com/post/102gl2f/image-rights-in-the-spotlight-again-as-zlatan-fires-shot-at-ea-sports-and-fifpro); [Freshfields](https://www.freshfields.com/en/our-thinking/blogs/technology-quotient/foul-play-ibrahimovic-and-the-role-of-digital-likeness-in-sports-video-games-102gpgj)

### Inferences
- Copying FM or EA attributes into another game would take a proprietary compilation that cost a lot of human effort to build. In the EU (Ireland), this likely engages the sui generis database right under Directive 96/9/EC as well as the EULA and copyright. This is an inference; no case specific to FM or EA was found.
- The safe route is to build your own ratings algorithmically from facts and public stats (see the last question), never seeded from FM or EA numbers.

### Gaps
- The exact FM EULA clause on extracting or redistributing database or editor data was not found. The Steam EULA link surfaced but was not read.
- Current researcher counts and database size for FM26 were not found. The most recent figures are about 925k players and 1,000+ researchers.

## How do community and open-source projects handle real player data?

### Takeaway
Open-source managers avoid shipping real names. Bygfoot removed real team and player names from its main distribution "because of copyright-trademark-whatever considerations" and offers real names only as a separate user-run update or download. That split between the game and community data packs is the common pattern.

### Cited Findings
- Bygfoot: "both the official team names and the real player names were removed from versions >= 1.6.2 and 1.7.2". Real names were offered as an additional download, and for versions 1.9.0 and later via a `bygfoot-update` script the user runs. — [Bygfoot download page](https://bygfoot.sourceforge.io/new/?p=39)
- openfootball publishes public-domain data on leagues, clubs and fixtures, which suits the structure layer of a game. — [openfootball.github.io](https://openfootball.github.io); [openfootball/clubs](https://github.com/openfootball/clubs)
- FM itself ships real data, and its community editor and data-update files circulate as user mods under SEGA's EULA. — [SEGA Privacy Hub](https://privacy.sega.com/ar/node/265)

### Inferences
- The most defensible design for a hobby game is to ship a fictional or generated default database and keep real-name data as an optional import. Even better, the import can come from CC0 Wikidata, which can be bundled outright.

### Gaps
- No primary source was found on how Ultimate Soccer Manager-style browser games, or other current hobby projects, license real names.
- How openfootball's players data was compiled is unverified.

## How big is a full database, and how often does it need updating?

### Takeaway
Commercial databases are very large: FM has about 925k past and present players, and EA FC about 19k licensed current players. A playable browser game can cover far less. Updates cluster around the two transfer windows (summer and January), with smaller corrections in between.

### Cited Findings
- FM database: about 925,000 past and present players (older info, around 2020–21). — [ESPN](https://global.espn.com/football/story/_/id/37608967/football-manager-2021-find-next-messi-club-scouts-use-it)
- EA FC 25: 19,000+ licensed players. — [EA](https://ea.com/games/ea-sports-fc/fc-25/news/authenticity)
- football-data.org's free tier covers 12 competitions, and paid tiers go to 30, 50 and 100 competitions. — [europeanpurpose.com](https://europeanpurpose.com/tool/football-data-org)
- Sportmonks advertises 2,200+ leagues. — [Sportmonks](https://www.sportmonks.com/football-api/)

### Inferences
- About 20 top divisions with 20 clubs each and about 25 players per squad comes to roughly 10,000 players, a reasonable first-release scope (my own arithmetic).
- Plan a full refresh after each window closes (around early September and early February) plus a lighter monthly pass for injuries and form.

### Gaps
- No authoritative source was found on how often FM or EA push in-season updates. EA does in-season live ratings updates, but this was not sourced here.

## What do paid APIs cost (in EUR where possible)?

### Takeaway
Entry-level football APIs cost about €0–30 a month for small coverage, about €50–130 a month for broad European coverage, and enterprise pricing on request. Every price below comes from snippets or third parties, because the official pages could not be fetched.

### Cited Findings
- **API-Football (api-sports.io):** Free 100 requests/day, Pro 7,500/day, Ultra 75,000/day. "All our plans include all competitions and endpoints". Third parties say paid plans start around $19 a month. — [API-Football pricing](https://www.api-football.com/pricing); [Slashdot](https://slashdot.org/software/p/API-Football/); [Sportmonks comparison (competitor)](https://www.sportmonks.com/football-api/alternatives/api-football/)
- **Sportmonks:** The official plans page snippet shows Advanced €69/month and All-In €129/month, with a 14-day trial, and says plans differ only by number of leagues and API calls. The homepage snippet says from €29/month. An older third-party structure listed Free (2 leagues), €29 (5), €99 (30) and €249 (120). Enterprise pricing is on request. The sources conflict. — [Sportmonks plans](https://www.sportmonks.com/football-api/plans-pricing); [Sportmonks home](https://www.sportmonks.com/football-api/); [europeanpurpose.com](https://europeanpurpose.com/tool/sportmonks); [Sportmonks new pricing blog](https://www.sportmonks.com/blogs/introducing-our-new-pricing-setup/)
- **football-data.org:** Free €0 (12 competitions). Standard €49 (30), Advanced €99 (50), Pro €199 (100). Another source says about $30 a month for Pro, which conflicts. — [europeanpurpose.com](https://europeanpurpose.com/tool/football-data-org); [Sportmonks alternative page (competitor)](https://www.sportmonks.com/football-api/alternatives/football-data-org/)

### Inferences
- None of these APIs supply potential, wages, contract lengths or attribute ratings in the FM sense. They supply fixtures, squads, lineups, events and player season stats, so wages, potential and ratings still have to be generated by the game.

### Gaps
- None of the official 2026 prices above could be verified, and whether VAT applies for Irish buyers was not checked.
- Which providers include transfers, injuries or market values on low tiers was not confirmed.

## How can real stats be turned into 1–100 attributes without copying a proprietary system?

### Takeaway
Use the standard public analytics method. Convert stats to per-90 rates, filter by minimum minutes, rank each rate as a percentile against position peers (ideally adjusted for league strength), then map percentiles onto your own attribute set with your own position weights. This is a generic, widely documented technique, not anyone's proprietary formula.

### Cited Findings
- A percentile is the player's per-90 value ranked within a peer group, such as same league and position. An 80th percentile means better than 80% of that group. — [DataMB guide](https://datamb.football/guide)
- FBref's scouting reports rank each stat as a percentile against same-position players over a period, with a minimum-minutes threshold, and without possession adjustment. — [FBref scouting reports explained](https://fbref.com:443/en/about/scouting-reports-explained)
- StatsBomb uses possession-adjusted (PAdj) defensive stats to normalise for opportunity. — [StatsBomb radar explainer](https://statsbomb.com/?p=57434)
- Squawka's 0–100 score weights per-90 outputs by their impact on games, with position-dependent weights. — [Squawka](https://www.squawka.com/en/?p=1398194)
- Soccermatics (Sumpter) teaches statistical scouting with per-90 and percentile methods on open data. — [Soccermatics: Statistical scouting](https://soccermatics.readthedocs.io/en/main/lesson3/ScoutingPlayers.html)
- EA's overall is a position-weighted sum of attributes. You can borrow the general idea, but avoid copying EA's attribute names, coefficients or values. — [Goal](https://www.goal.com/en/news/fifa-player-ratings-explained-how-are-the-card-number-stats/1hszd2fgr7wgf1n2b2yjdpgynu)

### Inferences
- Suggested pipeline (my own design synthesis):
  1. Identity layer from Wikidata (CC0).
  2. Stats layer from a licensed API, with the computed ratings stored and the raw API data not redistributed.
  3. Per-90 rates, then position-peer percentiles.
  4. Multiply by a league-strength coefficient, e.g. derived from European results (UEFA coefficients or your own Elo).
  5. Map to 1–100 with a curve, e.g. rating = 30 + 0.6 × adjusted percentile, so elite players land at 85–95.
  6. Mental and physical attributes, which stats capture poorly, come from noise around position averages.
  7. Potential comes from an age curve plus current rating.
  8. Wages and values come from your own formula (rating × age × league revenue tier), never from Transfermarkt.
- Low-minutes and youth players will be under-rated. Blend toward a league or age prior, i.e. Bayesian shrinkage.

### Gaps
- No public, published validation of percentile-to-game-rating mappings was found.

## EU/GDPR implications for a developer in Dublin (cross-cutting constraint)

### Takeaway
Players are identifiable people, so names, dates of birth, nationality, club, and especially injuries and health data are personal data under GDPR. SEGA, a large commercial publisher, runs a dedicated privacy notice for the footballers it profiles. Pure hobby use may fall under the household exemption, but publishing a game to the public almost certainly does not.

### Cited Findings
- SEGA publishes a GDPR-style privacy notice for "Football Professionals" covering the FM database, data sharing with customers and retention. This shows the industry treats player databases as personal-data processing. — [SEGA Privacy Policy for Professionals](https://www.footballmanager.com/privacy-policy-professionals); [sports-interactive.com version](https://sports-interactive.com/privacy-policy-professionals)
- A player in the UK filed a GDPR subject-access request to EA about FIFA data (Kotaku, 2018, older info). — [Kotaku](https://kotaku.com/one-fifa-player-in-the-united-kingdom-filed-a-gdpr-requ-1827870236)
- FIFPRO's policy says player data needs "collectively agreed standards" and protection of players' fundamental rights. — [FIFPRO policy position](https://fifpro.org/media/31intkan/fifpro-policy-position_player-data_eng.pdf)
- A UK action by 400+ professional footballers targeted gaming, betting and data companies over use of performance and tracking data without consent. The defendants and date were not confirmed in the snippet. — [Push Square](https://www.pushsquare.com/news/2020/11/fifa_21_rights_row_rumbles_on_as_fifpro_agents_weigh_in)
- FIFA's own data-protection portal lists consent and contract as legal bases for processing player data and names EA among partners. — [FIFA data protection portal](https://inside.fifa.com/data-protection-portal/professional-players)

### Inferences
- For a public game, the realistic legal basis is legitimate interests (Art. 6(1)(f)). That requires a balancing test, a public privacy notice, and Art. 14 information (data not obtained from the data subject), plus a way for players to object or be removed. The Irish Data Protection Commission would be the supervisor. This is an inference, not legal advice.
- Avoid health data (injury history counts as special-category data under Art. 9). Use fictional or generated injuries in-game instead.
- Keep the data to identity fields from public sources (Wikidata). Make attribute ratings clearly the game's own fictional assessment. Image rights (photos, likeness) are a separate licensing issue, so use no photos.
- A fictional-by-default database with optional user-imported real names (the Bygfoot model) greatly reduces both GDPR and IP exposure.

### Gaps
- No Irish DPC guidance or case law specific to sports-game databases was found.
- Whether a non-commercial free browser game could rely on the journalistic or household exemptions was not researched; it is likely not.
