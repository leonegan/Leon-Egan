# Build Gaffer on open facts, not licences

**The short answer:** ship Gaffer with **facts from free open sources**. Use **Wikidata** (CC0) and **openfootball** (public domain). Generate everything else yourself: ratings, wages, values, kits and injuries. Do **not** copy Football Manager, EA FC, Transfermarkt or FBref numbers. Do **not** ship crests, real kit designs, maker logos or league brand names. Use **real-world numbers as targets** for your engine and economy. Examples: about **2.6–3.1 goals per match**, about **0.12 xG per shot**, and a title winner on about **85–90 points**. Real player names are **personal data under GDPR**. The safest model is the one open-source games use. Ship a **fictional database by default**. Let users **opt in to real names** with an import file. You live in Dublin, so the **Irish Data Protection Commission** is your regulator. Everything below is research, **not legal advice**. Check the final plan with an **Irish IP and data solicitor** before you add ads, donations or paid features.

## Only two data sources are safe to bundle

**Key point:** only **Wikidata** and **openfootball** clearly let you copy and redistribute their data inside a game.

- **Wikidata:** structured data is **CC0** (public domain). Commercial reuse is allowed ([Wikidata:Licensing](https://www.wikidata.org/wiki/Wikidata:Licensing)).
  - Players are items of class **Q937857**. You pull them with SPARQL ([Wikidata Q937857](https://www.wikidata.org/wiki/Q937857?uselang=qu)).
  - You get **name, birth date, nationality, position and club history**.
  - Coverage has gaps. In one report, only **82.5%** of New Zealand footballer items had the field checked ([Wikidata NZ report](https://www.wikidata.org/wiki/Wikidata:WikiProject_New_Zealand/Reports/People)).
- **openfootball:** schema, data and scripts are **public domain**. "Use it as you please" ([football.json README](https://github.com/openfootball/football.json/blob/master/README.md)).
  - Best for **leagues, clubs, fixtures and results**.
  - Its player data is small.
- **Neither source has ratings, wages or market values.** You must generate those.

**Sources to avoid or use only live:**

| Source | What it has | Can you ship it in the game? |
|---|---|---|
| **StatsBomb Open Data** | Events, line-ups | **No.** Free for research and analytics only. You must credit StatsBomb ([README](https://github.com/statsbomb/open-data)) |
| **FBref** | Basic stats only | **Risky.** Advanced Opta stats were **removed on 20 Jan 2026** ([Awful Announcing](https://awfulannouncing.com/soccer/sports-reference-pulls-advanced-data-agreement-violation-dispute.html)) |
| **Kaggle EA FC / FIFA sets** | Ratings | **No.** Scraped from sofifa or EA. An uploader's "CC0" label grants nothing ([DagsHub](https://dagshub.com/Ln11211/ea-sports-fc-24-complete-player-dataset)) |
| **Transfermarkt datasets** | Values, transfers | **No.** Built with a scraper ([transfermarkt-datasets](https://github.com/dcaribou/transfermarkt-datasets)). Terms reportedly ban redistribution ([R-pkg-devel, 2018](https://stat.ethz.ch/pipermail/r-package-devel/2018q1/002405.html)) |
| **football-data.org** | Fixtures, tables, squads | **No snapshot.** Free tier is **€0**, 12 competitions, 10 calls a minute. You may **not keep the data after you cancel** ([terms](https://api.football-data.org/register)) |
| **API-Football / Sportmonks** | Fixtures, squads, stats | **Live use only.** Terms not checked. Sportmonks shows **€69** and **€129** a month plans ([Sportmonks](https://www.sportmonks.com/football-api/plans-pricing)) |

- All paid API prices came from search snippets. **Check them before you pay.**
- **FM and EA data is off-limits.** FM uses **1,000+ researchers** ([footballmanager.com](https://www.footballmanager.com/node/369)). In 2014 it licensed its database to Prozone as a commercial product ([PC Gamer](https://www.pcgamer.com/uk/football-manager-player-database-to-be-used-by-real-world-clubs)).
- Copying a database like that likely triggers the **EU database right** (Directive 96/9/EC). This is an inference. No court case on FM or EA data was found.

## Four legal limits shape every design choice

### 1. Trademarks: names, crests, league brands

- Club names, crests and league names like **"Premier League"** are **registered trademarks**.
- **Arsenal v Reed** (CJEU, 2002): unauthorised trade use of club marks infringes, **even as a "badge of support"** ([CURIA](https://curia.europa.eu/en/actu/communiques/cp02/aff/cp0291en.htm)).
- **Man Utd sued SEGA** over its name in Football Manager. FM used generic colour badges, not the crest. The case **settled in 2021** ([William Fry](https://www.williamfry.com/knowledge/manchester-united-settle-trade-mark-dispute-with-sega/)).
- Unlicensed games invent names. Examples: **"Man Blue"** and **"London FC"** in PES ([Goal](https://www.goal.com/en/lists/the-best-worst-fake-team-names-on-pes-pro-evo/anccdjz4ch841hslr7suaqk9j)). Also **"Lombardia FC"** and **"Milano FC"** in EA FC 27 ([Footy Headlines](https://www.footyheadlines.com/2777584276/italian-fake-teams-in-ea-sports-fc-27-milan-clubs-still-unlicensed-snake-kit-for-inter.html)).
- Trademark infringement needs use **"in the course of trade"**. A free game with no ads is **lower risk**. **Ads, donations or app-store sales push it toward commercial use.**

**Rule for Gaffer:**
1. Use **fictional club names by default**.
2. Use **descriptive league names**, like "Irish Premier Division". Avoid "SSE Airtricity" or "LaLiga".
3. **Never imply endorsement.**
4. Let users load a **real-names file** themselves.

### 2. Copyright and design rights: crests and kits

- **Crests are artistic works.** Copyright has **no non-commercial defence**.
- **Kit designs** can be protected by **EU design rights**:
  - **Unregistered:** 3 years, protects against copying.
  - **Registered:** up to **25 years** ([EUIPO](https://euipo.europa.eu/tunnel-web/secure/webdav/guest/document_library/contentPdfs/Design-Get-Protection_en.pdf)).
- **Deity Shoes** (CJEU, 18 Dec 2025): **no minimum creativity** is needed for design protection ([Taylor Wessing](https://www.taylorwessing.com/zh-hant/insights-and-events/insights/2026/02/the-threshold-for-design-protection-in-the-eu)).
- **Karen Millen v Dunnes**, an Irish referral, upheld design rights in a **striped shirt** ([Mason Hayes & Curran](https://www.mhc.ie/latest/insights/scope-of-design-protection-afforded-to-fashion-items)).
- The new EU design rules apply in full from **1 July 2026** ([Dept of Enterprise](https://enterprise.gov.ie/en/what-we-do/innovation-research-development/intellectual-property/industrial-designs/eu-design-reform-package/)).
- **Plain colours, stripes, hoops and sashes** have centuries of prior art. They are **very unlikely to be protected on their own**. One season's detailed graphic could be.

### 3. Database rights and terms of use

- **Facts are not copyrighted.** A player's birth date is a fact.
- **Large extractions** from someone's database can breach the **EU database right**. They can also breach the **site's terms**.
- Scraping is not banned outright in the EU. But it is **legally risky**, and breaking site terms is a separate risk ([soccerdata FAQ](https://soccerdata.readthedocs.io/en/stable/_sources/faq.rst.txt)).

### 4. GDPR: players are real people

- Names, birth dates, nationality and club are **personal data**.
- **SEGA runs a privacy notice for the footballers in FM** ([SEGA](https://www.footballmanager.com/privacy-policy-professionals)). That shows the industry treats this as data processing.
- A UK player sent EA a **GDPR subject-access request** about FIFA data ([Kotaku](https://kotaku.com/one-fifa-player-in-the-united-kingdom-filed-a-gdpr-requ-1827870236)).
- **Injury history is health data.** That is **special-category data** under GDPR Article 9.

**Rule for Gaffer (inference, not legal advice):**
1. Base: **legitimate interests**, Article 6(1)(f). Write a short **balancing test**.
2. Publish a **privacy notice**. Include **Article 14** information, because you did not get the data from the players.
3. Offer a **remove-me / object** route.
4. **Never store real injuries.** Generate fictional ones in-game.
5. **No photos or likenesses.** Image rights are licensed separately, through **FIFPRO** ([Lewis Silkin](https://sportsinsights.lewissilkin.com/post/102gl2f/image-rights-in-the-spotlight-again-as-zlatan-fires-shot-at-ea-sports-and-fifpro)).
6. Label all ratings as **the game's own fictional opinion**.

**The proven model:** **Bygfoot** removed real team and player names from its main download. Users fetch real names with a **separate update script** ([Bygfoot](https://bygfoot.sourceforge.io/new/?p=39)). FM fans do the same with **user-installed kit packs** ([GamesRadar](https://www.gamesradar.com/football-manager-2020-kits-how-to-download-install)).

## Players: turn facts into your own 1–100 ratings

**Key point:** use the **public analytics method**. That is per-90 stats, then position percentiles. It is generic. It is **nobody's proprietary formula** ([DataMB](https://datamb.football/guide); [Soccermatics](https://soccermatics.readthedocs.io/en/main/lesson3/ScoutingPlayers.html)).

**Pipeline (design suggestion from the notes):**
1. **Identity** from Wikidata: name, birth date, nationality, position, club.
2. **Stats** from a licensed API, if you want real form. **Store only your computed ratings.** Do not redistribute the raw API data.
3. Convert stats to **per-90 rates**. Set a **minimum-minutes** filter.
4. Rank each rate as a **percentile** against same-position players.
5. Multiply by a **league-strength factor**. Use UEFA coefficients or your own Elo.
6. Map to 1–100: **rating = 30 + 0.6 × adjusted percentile**. Then stretch the top so elite players land around **85–95**.
7. **Mental and physical attributes:** stats capture these badly. Use **random noise around position averages**.
8. **Low-minutes and young players:** blend toward a league or age average. This is called **shrinkage**.
9. **Potential** = current rating + an **age curve**.
10. **Wages and values** come from **your own formula** (see the money section). Never from Transfermarkt.

**Scope:** about **20 top divisions × 20 clubs × 25 players ≈ 10,000 players**. That is a sensible first release. EA FC 25 had **19,000+** licensed players ([EA](https://ea.com/games/ea-sports-fc/fc-25/news/authenticity)).

**Updates:** do a **full refresh after each window closes**, in early September and early February. Do a **light monthly pass** in between.

## Clubs and leagues: copy the rules, not the brands

**Key point:** league rules are facts. Copy them for realism. Rename the brands.

### League of Ireland (calendar-year season)

- **Premier Division:** **10 clubs**. Each pair plays **4 times**, so **36 games** per club.
- **2026 season:** **6 Feb – 30 Oct** ([Wikipedia mirror](https://wiki.krisyotam.com/content/wikipedia_en_all_nopic_2026-03/2026_League_of_Ireland_Premier_Division)).
- **10th is relegated.** **9th plays a play-off** against the First Division play-off winner.
- First Division play-off: **2nd v 5th** and **3rd v 4th** ([Balls.ie](https://balls.ie/football/new-league-of-ireland-playoffs-378689)). The year this format started is unconfirmed.
- Promotion/relegation play-off in the week ending **8 Nov 2026** ([League of Ireland](https://www.leagueofireland.ie/news/key-dates-schedule-confirmed-2026-loi-season/)).
- New third tier, **FAI National League**: 3 groups of 5. **No promotion in 2026** ([FAI](https://www.fai.ie/latest/new-fai-national-league-season-everything-you-need-know/)).
- **Game rule:** support **two season types**. One runs **Feb–Nov** (Ireland). One runs **Aug–May** (most of Europe).

### Other leagues and Europe

- **Premier League 2026/27** started **22 Aug 2026** ([Premier League](https://www.premierleague.com/en/news/4664145/when-does-summer-2026-premier-league-transfer-window-open-and-close)).
- **Ligue 1:** **18 clubs**. 18th goes down. **16th plays a play-off** ([Liquipedia](https://liquipedia.net/lab/Football/FFF/Ligue_1/2026-27)).
- **Champions League:** **36-club league phase** ([UEFA](https://www.uefa.com/news-media/news/02a4-2060ea59fbc5-4be94b1fbe5a-1000--access-list-track-which-sides-will-play-in-the-2026-27-uef/)).
- **England and Spain** won the extra **"European Performance Spots"** for 2026/27 ([UEFA](https://www.uefa.com/uefachampionsleague/news/02a2-1fdbe9a25733-8d37ff5f9226-1000--2026-27-uefa-champions-league-liverpool-and-real-betis-se/)).
- **Game rule:** give the **top two countries by coefficient** one extra Europe place each season.
- Formats for the Bundesliga, Serie A, La Liga, the EFL and Scotland were **not verified**. Check them before you hard-code them.

### Transfer windows

| League | Summer 2026 | Winter |
|---|---|---|
| **England** | 15 Jun – 1 Sep | 1 Jan – 1 Feb 2027 ([Premier League](https://www.premierleague.com/en/news/4664145/when-does-summer-2026-premier-league-transfer-window-open-and-close); [Arsenal](https://www.arsenal.com/news/transfer-windows-confirmed-for-202627-season-aKDa80B8CnMD)) |
| **La Liga** | 1 Jul – 1 Sep | Not verified |
| **Serie A** | 29 Jun – 1 Sep | Not verified |
| **Bundesliga** | 1 Jul – 31 Aug ([ESPN](https://africa.espn.com/football/story/_/id/48833505/when-does-summer-transfer-window-close-premier-league-serie-laliga-bundesliga-ligue-1)) | Not verified |
| **League of Ireland** | 1 Jul – 28 Jul | 1 Dec – 22 Feb ([KDFL, secondary](https://www.kdfl.ie/post/noticeboard-22-03-206)) |

The Irish dates come from a **secondary source**. Confirm them with the FAI.

### Squad rules (Premier League model)

- **25-player squad.** At most **17 non-homegrown**.
- **Homegrown:** 3 seasons or 36 months at a club in England or Wales **before age 21**.
- **Under-21s** sit **outside the 25** ([Premier League](https://www.premierleague.com/en/news/4097471)).
- **5 subs** in **3 windows** plus half-time. **9 named subs** ([Brighton](https://www.brightonandhovealbion.com/media-article/Potter-happy-with-five-subs-rule)).
- **Work permit (GBE):** **15 points** = automatic pass. **10–14 points** = exceptions panel ([The FA](https://www.thefa.com/news/2020/dec/01/gbe-points-based-system-launched-011220)).
- **Game rule:** give each player a **work-permit score**. Base it on caps, minutes and league strength.

### Club facts

- Use **Wikidata** for **stadium, capacity, founding year and colours**.
- Do **not** bundle crests from Wikimedia Commons. Most are **non-free logos**.
- Do **not** copy Wikipedia prose. It is **CC BY-SA**, which needs attribution and share-alike.

## Kits: colours and patterns only

**Key point:** colours and basic patterns are safe. **Logos, crests and season-specific graphics are not.**

**How the big games do it:**
- EA turned Juventus into **"Piemonte Calcio"**, with its own badge and kits ([EA](https://www.ea.com/games/fifa/news/fifa-20-piemonte-calcio)).
- FM signed a **four-year Premier League licence** in 2024. It relies on **fan kit packs** for most other leagues ([Football Manager](https://www.footballmanager.com/news/football-manager-26-licences)).

**Build steps:**
1. Store each kit as data: `{ primary, secondary, tertiary, pattern, sleeves, collar, shorts, socks }`.
2. Patterns: **plain, stripes, hoops, sash, halves, quarters, pinstripes, chevron**.
3. Draw with an **SVG shirt outline** as a clip path. Fill patterns inside it. This is how Wikipedia's kit template layers colour and pattern ([Wikipedia](https://wikipedia.com/wiki/Template:Football_kit)).
4. Each kit is about **2–4 KB**. Cache it.
5. Add **home, away and third kits**. Run a **colour-clash check** to pick the away kit.
6. Use **fictional kit makers and sponsors**. No real logos.
7. Optional: a **custom-kit editor**. Keep user images **on the user's device**. Do not host them.

### Kit money: real-world benchmarks

| Deal | Real figure | About EUR a year |
|---|---|---|
| **Man City – Puma** (kit) | ~£100m/yr, 10 years ([ESPN](https://global.espn.com/football/story/_/id/45744564/man-city-extend-puma-partnership-10year-1bn-deal-sources)) | **€116m** |
| **Man Utd – Adidas** (kit) | ~£90m/yr to 2035 ([SI](https://www.si.com/soccer/biggest-premier-league-kit-deals-ever-ranked)) | **€105m** |
| **Liverpool – Adidas** (kit) | over £60m/yr ([Sportcal](https://www.sportcal.com/sponsorship/liverpool-confirms-adidas-kit-deal-to-end-nike-ties)) | **€70m+** |
| **Real Madrid – Emirates** (shirt) | ~£85m/yr ([LiveScore](https://www.livescore.com/en/news/football/premier-league/8-of-the-premier-leagues-most-lucrative-shirt-sponsors-as-liverpool-announce-huge-deal-planet-football/)) | **€99m** |

Sources disagree on these figures. Treat them as rough.

- **Clubs get little from each shirt.** The royalty is usually **7.5–15%**, sometimes **20%** ([GOAL](https://www.goal.com/en/news/how-much-money-do-football-clubs-make-from-shirt-sales/gv14e9wc0vny1vtyr0rxqqan5)).
- On an £80 shirt (about **€93**), the club's licence fee is about **£4.80**, or **€5.60** ([Footy Headlines](https://www.footyheadlines.com/2023/07/full-breakdown-price-of-football-shirt.html)).
- **Bohemians** are the Irish outlier. Merchandise was about **€2m of €4.5m** turnover in 2024 ([Business Post](https://www.businesspost.ie/news/bohemians-see-balance-sheet-grow-after-worldwide-demand-for-football-shirts/)).
- Other LOI clubs are estimated at **5–10%** of turnover from merchandise ([the42](https://www.the42.ie/league-of-ireland-jerseys-2-6576858-Dec2024/)).

**Kit income formula (design suggestion):**

```
KitIncome = SupplierFee(tier) + Royalty(0.10–0.15) × ShirtsSold × Price
Price: ~€70–100 elite, ~€60–75 Irish clubs
ShirtsSold scales with fanbase, success and a random "cult design" event
```

Spike sales at **kit launch**, after **trophies** and at **Christmas**.

## Money: transfers, wages and finance rules in EUR

GBP figures are converted at about **£1 = €1.16**. That rate is an approximation.

### Transfer market scale

- **Premier League summer 2026:** about **£3.46bn gross**, or **€4.0bn**. Net spend was about **£1.3bn**, or **€1.5bn** ([Sporting Tribune](https://sportingtribune.com/premier-league-clubs-smash-summer-transfer-record-with-3-46bn-spending/); [Soccer Strategist](https://soccerstrategist.substack.com/p/premier-league-transfer-spending-2026)).
- **Record 2026 fee:** Enzo Fernández, Chelsea to Man City, about **£125m (€145m)**. Man City spent about **£458m (€530m)** in one window ([India TV](https://www.indiatvnews.com/sports/football/premier-league-clubs-break-all-time-transfer-fee-record-by-spending-over-rs-38-000-cr-in-summer-2026-09-02-1053051)).
- In 2025 the PL **outspent the other big four leagues combined** ([Al Jazeera](https://www.aljazeera.com/sports/2025/8/21/premier-league-breaks-record-summer-transfer-spending-figures)). La Liga spent about **£645m (€750m)** ([Gulf News](https://gulfnews.com/amp/story/sport%2Ffootball%2Fhow-much-did-each-top-5-european-league-spend-in-this-summer-transfer-window-1.500256761)).
- **Game target:** PL clubs spend about **5× more** per window than any other league.

### Wages

- **PL total wages:** a record **£4.4bn (€5.1bn)** in 2024/25 ([Euronews / Deloitte](https://www.euronews.com/2026/07/08/premier-league-clubs-pre-tax-losses-surged-more-than-600-in-a-single-season)).
- **Base wages 2025/26:** PL about **€2.40bn**, La Liga about **€1.45bn**, Serie A about **€1.17bn** ([Capology via Sportstalk Florida](https://sportstalkflorida.com/?p=382753)).
- **PL average:** about **€5.25m a year** ([FootyStats](https://footystats.org/england/premier-league/salaries)).
- **League of Ireland:** wages plus amortisation about **€18m** across the league in 2024 ([the42](https://www.the42.ie/article.php?id=6968038)).

**Suggested weekly wage bands (unsourced estimates, check them):**

| League | Typical player | Stars |
|---|---|---|
| Premier League | **€50–70k** | **€250–600k** |
| Spain, Germany, Italy | **€25–40k** | **€300k+** |
| Championship | **€8–15k** | **€40k+** |
| Eredivisie | **€5–10k** | **€30k+** |
| League of Ireland | **€400–1,000** | **€1,500–2,500** |

### Market value formula

Real models (CIES) use **contract length, age, career progress, international status, performance and club wealth** ([CIES](https://football-observatory.com/IMG/pdf/mr53en.pdf)). Transfermarkt values come from **crowd debate**, decided by staff. They are **biased** predictors of real fees ([Erasmus paper](https://repub.eur.nl/pub/120757/Repub_120757_O-A.pdf)).

**Suggested formula (design choice, not sourced):**

```
Value = Base × AgeMult × ContractMult × LeagueMult × FormMult × IntlMult
Base ≈ €0.3m × exp(0.10 × (ability − 50))
   → ability 70 ≈ €2.2m, 85 ≈ €10m, 90 ≈ €16m (before LeagueMult)
AgeMult: 19 → 1.0 | 23 → 1.2 (peak) | 27 → 1.0 | 31 → 0.45 | 35 → 0.08
ContractMult: 4y+ 1.0 | 2y 0.80 | 1y 0.55 | ≤6 months 0.25 | expired 0
LeagueMult: PL 1.6 | Spain/Germany/Italy 1.15 | France 1.0 | Netherlands/Portugal 0.7
            | Championship 0.6 | Scotland 0.3 | Ireland 0.05–0.1
AskingPrice = Value × (1 + 0.3 × SellerReluctance) × BuyerWealth(1.0–1.3)
```

**Why value peaks before ability:** younger players have more resale years left. CIES explained that **Ronaldo ranked only 49th** because of his age and short contract ([ESPN](https://www.espn.com/soccer/story/_/id/37489497/why-cristiano-ronaldo-only-49th-most-valuable-cies-explains)).

### Transfer rules to build in

1. **Free transfer (Bosman):** out-of-contract players move for nothing.
2. **Pre-contract:** a player can agree a move with **6 months or less** left.
3. **Solidarity:** **5%** of an international fee goes to the clubs that trained the player from age 12 to 23.
4. **Sell-on clauses:** usually **10–20%**.
5. **Add-ons:** usually **10–30%** of the headline fee.
6. **Instalments:** over **3–5 years**.
7. **Loans:** fee about **5–15%** of value, with an option or obligation to buy.
8. **Agent fees:** about **5–10%** of the fee plus **3–6%** of wages.

Items 1–8 are general knowledge from the notes. They were **not re-checked** against FIFA's rulebook.

- **Agent fee cap:** FIFA suspended its cap in Dec 2023 ([FIFA](https://inside.fifa.com/en/news/information-on-the-preliminary-injunction-granted-by-the-landgericht)). FIFA says the **EU Court of Justice upheld it on 16 July 2026** ([FIFA](https://inside.fifa.com/en/news/welcomes-court-of-justice-european-union-decision-football-agent-regulations)). The restart date is **unconfirmed**.

### Revenue and prize money

- **European football** passed **€40bn** revenue in 2024/25 ([The Star / Deloitte](https://www.thestar.com.my/sport/football/2026/07/08/soccer-european-football-revenue-breaks-40-billion-but-growth-is-slowing-says-deloitte)).
- **PL revenue:** **£6.8bn (€7.9bn)**. Broadcast was **£3.4bn**. Clubs still made a **£948m (€1.1bn) pre-tax loss** ([Euronews](https://www.euronews.com/2026/07/08/premier-league-clubs-pre-tax-losses-surged-more-than-600-in-a-single-season)).
- **Real Madrid:** **€1.161bn** revenue, **€594m** commercial ([Deloitte](https://www.deloitte.com/uk/en/about/press-room/real-madrid-tops-deloitte-football-money-league.html)).
- **Champions League:** **€18.6m** just for the league phase. A winner earns about **€110.8m** before value-pillar money ([UEFA](https://www.uefa.com/news-media/news/028c-1a963496826a-bf40705cb183-1000--mens-competitions/); [SI](https://www.si.com/soccer/champions-league-prize-money)).
- **League of Ireland:** **€38.1m** total club revenue in 2023. Tickets were **28%**, transfers **19%** ([FAI](https://fai.ie/download_file/view/b83b0e2d-c504-41b4-8fcf-2d62b9450d6e)).
- **Game rule:** a European run can **double an Irish club's budget**. This is the Shamrock Rovers story. Make it a key career goal.

### Spending rules

| Rule | Limit | Penalty |
|---|---|---|
| **UEFA squad cost** | ≤ **70%** of revenue ([UEFA Art. 94](https://documents.uefa.com/r/UEFA-Club-Licensing-and-Financial-Sustainability-Regulations-2025/Article-94-Squad-cost-rule-Online)) | Fines. Strasbourg got **€25m** and Villa **€22.5m** in July 2026 ([Sky Sports](https://www.skysports.com/football/news/11677/13559340/aston-villa-chelsea-newcastle-and-nottingham-forest-fined-by-uefa-for-breaching-financial-rules)) |
| **PL Squad Cost Ratio** (from 2026/27) | ≤ **85%** ([Sky Sports](https://www.skysports.com/football/news/11095/13473576/premier-league-clubs-approve-new-squad-cost-ratio-rules-to-replace-psr)) | Fine above 85%. **Points deduction above 115%** |
| **League of Ireland** | Player wages ≤ **65%** of income ([the42](https://www.the42.ie/article.php?id=6968038)) | Use a registration embargo in-game |

**Game formulas:**

```
SquadCost = all wages + Σ(fee ÷ contract years, max 5) + agent fees
Ratio     = SquadCost ÷ (Revenue + net profit on player sales)
ProfitOnSale = Fee − (original fee − amortisation so far)   // academy players = pure profit
```

## Realism benchmarks: tune the engine to these numbers

### Match stats

| Stat | Target | Source |
|---|---|---|
| **Goals per match** | Bundesliga **3.14**, Ligue 1 **2.96**, PL **2.93**, La Liga **2.62**, Serie A **2.56** (2024-25) | [Sportradar](https://europeangaming.eu/portal/latest-news/2025/05/29/183668/sportradars-98000-goal-analysis-reveals-europes-most-exciting-soccer-league-for-the-fans/) |
| **xG per shot** | about **0.12** (1 in 9 shots scores) | [Statz.ai](https://statz.ai/stats/what-is-xg) |
| **Shots per team** | about **10.7–14.5** per match (PL 2025-26) | [StatMuse](https://www.statmuse.com/fc/ask/premier-league-xg-per-shot-by-team-2025-2026) |
| **Home wins** | **41–47%** (mid-season 2024-25) | [SportyTrader](https://www.sportytrader.com/us/news/stats-across-top-european-leagues-and-mls-2024-2025/) |
| **Yellow cards** | about **5.1** per PL match (2024-25 high) | [The Analyst](https://theanalyst.com/articles/premier-league-2024-25-data-trends-stats) |
| **Fouls** | PL about **22**, Serie A up to about **30** | [Sportingpedia](https://www.sportingpedia.com/2025/12/11/where-fouls-are-most-common-and-how-quickly-they-lead-to-yellow-cards-in-europes-top-5-leagues/) |
| **Corners** | about **9.7–10.4** per match | [FootyStats](https://footystats.org/stats/average-corners) |
| **Penalties** | about **0.24** per PL match long-run | [FourFourTwo](https://www.fourfourtwo.com/news/penalty-awards-in-the-premier-league-back-to-a-typical-level-so-far-this-season-1633969679000) |

- **Results split to aim for:** home **42–46%**, draw **23–27%**, away **29–33%**. Draw and away ranges are derived, not sourced.
- **Give leagues a style.** The Bundesliga scores more. Serie A fouls more. This is cheap realism.
- For more data, use **football-data.co.uk CSVs**. Check their terms before you bundle them.

### Season targets

Run **hundreds of simulated seasons**. Check these numbers.

- **Champion:** about **85–90 points**. The PL-era average is **87.7**. The lowest winner had **75** ([Premier League](https://www.premierleague.com/en/news/4076323)).
- **17th place:** about **35 points** ([Premier League](https://www.premierleague.com/en/news/4650526/why-more-points-than-usual-are-needed-for-premier-league-safety/)).
- **Survival:** about **80%** on 38 points, **90%** on 40, **100%** on 43+ ([Significance](https://significancemagazine.com/english-premier-league-do-40-points-always-save-you-from-relegation/)).
- **Pre-season favourite wins:** about **35%** (2003–2020) and **6–7 of the last 10** ([Sports Betting Trends](https://www.sportsbettingtrends.co.uk/football/favourite-premier-league/)). Arsenal won 2025-26 when Liverpool were favourites.
- **Too predictable** if the favourite wins **80%+**. **Too random** if it wins **under 25%**.

### Injuries

- **Matches are about 7× riskier than training:** **27.5 vs 4.1** injuries per 1,000 hours ([BJSM](https://bjsm.bmj.com/content/early/2009/06/23/bjsm.2009.060582.full.pdf)).
- **Rates fall about 3% a season** over 18 seasons. Do not use old rates unscaled ([ECIS study](https://pmc.ncbi.nlm.nih.gov/articles/PMC8458074)).
- **Muscle injuries** are about **55%** of time-loss injuries ([PMC9985757](https://pmc.ncbi.nlm.nih.gov/articles/PMC9985757)).
- **Hamstrings:** **24%** of injuries ([BJSM blog](https://blogs.bmj.com/bjsm/2023/01/20/footballs-burden-hamstring-injuries-in-professional-mens-football-2/)). Median layoff **12 days** ([BJSM](https://bjsm.bmj.com/content/50/12/731.full)).
- **ACL:** about **247 days** out, with reduced form afterwards ([PMC9859836](https://pmc.ncbi.nlm.nih.gov/articles/PMC9859836/)).
- **Training load:** keep the ratio of recent load to normal load at **0.8–1.3** ([meta-analysis](https://link.springer.com/article/10.1186/s13102-025-01332-x)). The science is **contested**. Use it as a game rule, not a fact.

**Injury rules:**
1. Risk per player per 90 minutes ≈ **0.041**. That is about **0.9 injuries per match** across both teams.
2. Layoff mix: about **40%** under 1 week, **55%** 1–4 weeks, a small **long tail**.
3. Raise non-contact risk sharply when load ratio goes above **1.5–2.0**.
4. **Never use real players' real injuries.** That is health data.

### Player development

- **Outfield peak:** about **25–27** ([Frontiers 2019](https://www.doi.org/10.3389/fpsyg.2019.00076)).
- **Wingers peak and decline first.** **Goalkeepers and centre-backs peak last**, and can hold until about **31** ([ESPN](https://global.espn.com/football/story/_/id/37467220/soccer-age-curves-show-goalkeepers-central-defenders-peak-latest)).
- **Academy success:** only **4%** of talented teenagers reached top-tier football ([University of Essex](https://www.essex.ac.uk/news/2024/06/27/just-four-per-cent-of-teenage-academy-players-make-it-to-top-tier-football)).
- **First-team training helps:** at Athletic Club, **35%** of players promoted to the first team became regulars, against **8%** from the second team ([ScienceDirect](https://www.sciencedirect.com/science/article/abs/pii/S1440244023004875)).

**Development rules:**
1. Peak ages: winger **25–26**, striker **25–27**, midfielder **26–28**, centre-back **27–29**, goalkeeper **28–32**.
2. **Pace drops first**, from about 28. **Mental attributes hold or rise** into the early 30s.
3. A youth intake of **15–20 players** should give **0–2 first-team regulars**.
4. **First-team training time** raises a youngster's growth.
5. Generate **varied names and nationalities**. Repetitive youth names are a long-running EA complaint ([Steam](https://steamcommunity.com/app/2669320/discussions/0/4845400193810803555)).

## What FM26 and FM27 teach a solo developer

- **FM26 flopped on its interface, not its match engine.** Steam reviews fell to **"Mostly Negative"** ([PCGamesN](https://www.pcgamesn.com/football-manager-26/steam-score-criticism)). TechRadar called it "essentially a beta for FM27" ([TechRadar](https://www.techradar.com/gaming/football-manager-26-review)).
- **FM27 came back.** It scored **82** on OpenCritic ([OpenCritic](https://opencritic.com/game/21676/view)). Reviewers praised the clearer UI and **"Tactical Effectiveness"** feedback ([TheGamer](https://www.thegamer.com/football-manager-27-review/)).
- **Players value realism over looks.** Wishlists put **smarter AI and realistic transfers** first ([VideoGamer](https://www.videogamer.com/features/the-ultimate-football-manager-2026-wishlist-what-everyone-wants-from-fm26)). Online competitive play got only **0.67%** of votes in one poll ([VideoGamer poll](https://www.videogamer.com/?p=1162178)).

**Design priorities:**
1. A **fast, dense, keyboard-friendly UI**.
2. **Tactical feedback** that explains *why* a tactic works.
3. **In-match data:** xG timeline, shot map, pass map.
4. **Realistic transfers and negotiations.**
5. **Editor and modding support.** This is also your legal escape hatch for real names and kits.
6. **No monetisation in single-player.** EA was criticised for this ([AOL](https://www.aol.com/articles/ea-sports-fc-26-review-160000595.html)).
7. Use **your own feature names and attribute scale**. Do not copy FM's.

## Conclusion

The legal limits and the realism goal point the same way. A licensed game gets realism from **copied data**. Gaffer gets it from **calibrated behaviour**: goals, points, fees, wages and injuries that land in real ranges. Players notice whether the **world behaves** like football more than whether the names are real. That makes a **fictional-by-default, moddable** game a strength, not a compromise. The editor carries the real names, under the user's control.

Two things are still uncertain. First, **paid API terms and prices** were not read at source. Second, several **league formats, windows and squad rules** outside England, France and Ireland were not verified. Treat those as **config values to check**, not constants. The highest-value Irish angle is the **League of Ireland economy**. It has a 65% wage cap, a February–November season, and European money that can double a budget. No major game models it in depth.

## Next steps

1. **Pull identity data** from Wikidata with SPARQL (Q937857). Store the licence note.
2. **Import leagues and fixtures** from openfootball.
3. **Write your attribute pipeline:** per-90 → percentile → league factor → 1–100.
4. **Build the SVG kit generator** with 8 patterns and a clash check.
5. **Code the value, wage and squad-cost formulas** from this report as config files.
6. **Run 500 simulated seasons.** Check goals, results split, champion points and injuries.
7. **Write a privacy notice** and a **remove-me** process. Store no real injuries.
8. **Ship fictional names by default.** Add an **opt-in real-names import**.
9. **Book one hour with an Irish IP and data solicitor** before adding ads or donations.
