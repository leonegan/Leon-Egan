# Real-World Football Benchmarks and Management-Game Realism Features (as of Dec 2026)

Research note: in this session, direct page fetches were blocked by network policy (pmc.ncbi.nlm.nih.gov and pcgamer.com failed to resolve), so findings come from search-result summaries of the cited pages. Figures should be checked against the primary page before being hard-coded. Items marked "unsourced" in Inferences come from general domain knowledge, not from a source found in this pass.

## Match-level stats: goals, results split, shots, xG, cards, corners, fouls, penalties

### Takeaway
Top-flight European football in 2024-25 averaged about 2.5-3.2 goals per match (Bundesliga highest, Serie A lowest). A shot is worth about 0.12 xG on average, so roughly 1 in 9 shots is scored. Home teams win about 41-47% of matches. Yellow cards in the Premier League rose sharply in 2024-25, to about 5 per match by mid-season. Penalties run at about 0.24-0.33 per match.

### Cited Findings
- **Goals per match, 2024-25 full season (Sportradar):** Bundesliga 3.14, Ligue 1 2.96, Premier League 2.93, La Liga 2.62, Serie A 2.56. A Ligue 1 report gives Serie A as 2.54. — [European Gaming / Sportradar](https://europeangaming.eu/portal/latest-news/2025/05/29/183668/sportradars-98000-goal-analysis-reveals-europes-most-exciting-soccer-league-for-the-fans/); [Ligue 1](https://ligue1.com/en/articles/l1_article_2627)
- **Premier League goals per match by season:** 2.93 in 2024-25, the second-highest-scoring season in PL history. 2023-24 averaged 3.28. — [Premier League](https://www.premierleague.com/news/4322877); [The Analyst](https://theanalyst.com/articles/premier-league-2024-25-data-trends-stats)
- **Home win share, 2024-25 at about the halfway point:** La Liga 47%, Ligue 1 47%, Bundesliga 44%, Premier League 42%, Serie A 41%. Full-season figures were not found. — [SportyTrader](https://www.sportytrader.com/us/news/stats-across-top-european-leagues-and-mls-2024-2025/)
- **Premier League 2023-24 (prior season):** about 46% home wins and 32% away wins, which implies about 22% draws. — [SoccerStats](https://www.soccerstats.com/homeaway.asp?league=england_2024)
- **Falling home wins:** Opta reported in January 2025 that Premier League home wins had dropped to levels last seen during COVID (no-crowd) seasons. — [The Analyst](https://theanalyst.com/articles/premier-league-home-wins-covid-levels)
- **xG per shot:** the average Premier League shot in 2025-26 was worth about 0.12 xG, and about 1 in 9 shots was scored. — [Statz.ai](https://statz.ai/stats/what-is-xg)
- **xG per shot by team, PL 2025-26:** ranged from about 0.10 (Aston Villa) to 0.15 (Brentford). Shots per match ranged from about 10.7 (Brentford) to 14.5 (Arsenal). — [StatMuse](https://www.statmuse.com/fc/ask/premier-league-xg-per-shot-by-team-2025-2026)
- **Team shot volume:** Liverpool led the PL in 2024-25 with about 17.1 shots per game (third-party aggregator, data provider unspecified). — [legz.com.au](https://www.legz.com.au/epl/teams/liverpool/stats?season=2024-25)
- **xG models are not comparable across providers.** — [Wikipedia: Expected goals](https://en.wikipedia.org/wiki/Expected_goals)
- **Yellow cards:** 5.1 yellows per PL match at the 100-game mark of 2024-25, 21.1% above the previous all-time high. — [The Analyst](https://theanalyst.com/articles/premier-league-2024-25-data-trends-stats)
- **Fouls per match (late-2025 sample):** Serie A 29.75, La Liga 25.57, Ligue 1 24.66, Premier League 21.98 (lowest). An early-2026-27 sample from another site gives La Liga 23.65, PL 22.7, Serie A 21.75 and Ligue 1 21.67; that source is internally inconsistent. — [Sportingpedia](https://www.sportingpedia.com/2025/12/11/where-fouls-are-most-common-and-how-quickly-they-lead-to-yellow-cards-in-europes-top-5-leagues/); [Malter Analytics](https://www.malteranalytics.com/blog/2026-09-07-europe-league-comparison)
- **Corners per match:** Bundesliga 10.37, La Liga 9.99, PL 9.65 (FootyStats). Ligue 1 is about 10.07. An early-2026-27 Bundesliga sample shows 11.4. — [FootyStats](https://footystats.org/stats/average-corners); [Malter Analytics](https://www.malteranalytics.com/blog/2026-09-07-europe-league-comparison)
- **Goals from corners:** fell to 135 in the PL in 2024-25, from 171 the season before. — [The Analyst](https://theanalyst.com/articles/premier-league-2024-25-data-trends-stats)
- **Red cards (early 2026-27, small sample):** about 0.03 per match in the PL, 0.11 in the Bundesliga and 0.23 in La Liga. — [Malter Analytics](https://www.malteranalytics.com/blog/2026-09-07-europe-league-comparison)
- **Penalties:**
  - The long-run PL rate is about 0.24 per match, or roughly one every four games.
  - 2020-21 was a record with 125 penalties in 380 games (0.33 per match).
  - 2021-22 had 103 (0.27 per match).
  - 2018-19 had 84 and 2017-18 had 56.
  - [FourFourTwo / PA](https://www.fourfourtwo.com/news/penalty-awards-in-the-premier-league-back-to-a-typical-level-so-far-this-season-1633969679000); [Premier League](https://premierleague.com/news/1225606)

### Inferences
- An engine calibrated to about 2.6-3.1 goals per match, 0.11-0.12 xG per shot and about 24-27 total shots per match (about 12-13.5 per team) would match top-flight output. The total-shots range is derived from the team figures above, not from a cited league total.
- Results split to target: home win 42-46%, draw 23-27%, away win 29-33%. The draw and away ranges are derived from the figures above.
- Let leagues differ in style: the Bundesliga is high-scoring with many corners, Serie A has more fouls and fewer goals, and La Liga has more cards. This gives a cheap and realistic flavour between nations.
- Unsourced, commonly cited benchmarks (verify before use): shots on target are about 33-35% of shots; the penalty conversion rate is about 75-80%; team possession usually ranges from about 38% to 65% across a season, with single matches reaching about 25-75%; the average match has about 1 red card per 8-10 matches across the big leagues.

### Gaps
- No full-season league totals were found for shots per match, shots on target per match or fouls in one consistent source. FBref and Opta pages could not be fetched; check FBref's "Squad Standard Stats" and football-data.co.uk CSVs (columns HS/AS, HST/AST, HF/AF, HC/AC, HY/AY, HR/AR).
- No sourced possession distributions.
- No full-season 2024-25 or 2025-26 home/draw/away split for each league. Compute it from football-data.co.uk results.

## Season-level patterns: champions, relegation, goal difference, favourites

### Takeaway
Over the whole Premier League era, champions average about 87-88 points, while recent seasons run higher (over 90). The 17th-placed team averages about 35 points. 40 points is usually but not always safe, and 43 or more has never been relegated. The pre-season favourite wins the title only about 35-60% of the time, depending on the period.

### Cited Findings
- **Champions' points:** the all-time average is 87.7 across the PL era (the first three seasons had 42 matches). Manchester City under Guardiola averaged 92.6 over nine seasons. The lowest title-winning totals are 75 (Man Utd 1996-97), 78 (Arsenal 1997-98) and 79 (Man Utd 1998-99). — [Premier League](https://www.premierleague.com/en/news/4076323); [Sports Betting Trends](https://www.sportsbettingtrends.co.uk/football/premier-league-winning-points-totals/)
- **17th place (first safe position):** averages about 34.5-35.6 points since 1995-96, depending on source and cutoff. — [Premier League](https://www.premierleague.com/en/news/4650526/why-more-points-than-usual-are-needed-for-premier-league-safety/); [Yahoo Sports](https://sports.yahoo.com/articles/many-points-stay-premier-league-163303139.html)
- **Relegation extremes:**
  - The highest relegated total is 42 (West Ham, 2002-03).
  - Sunderland (1996-97) and Bolton (1997-98) went down on 40.
  - The lowest total to survive is 32 (Nottingham Forest, 2023-24).
  - [FourFourTwo](https://www.fourfourtwo.com/competition/what-is-the-highest-points-total-for-a-relegated-team-in-premier-league-history); [Premier League](https://www.premierleague.com/en/news/4650526/why-more-points-than-usual-are-needed-for-premier-league-safety/)
- **Survival probability by points:** about 80% on 38 points, 90% on 40 points and 100% on 43 or more (over 30 seasons). — [Significance magazine](https://significancemagazine.com/english-premier-league-do-40-points-always-save-you-from-relegation/)
- **Pre-season favourite wins the league:**
  - 6 of 17 seasons (about 35%) from 2003-04 to 2019-20.
  - 6 or 7 of the last 10 seasons, depending on the source.
  - In 2025-26, Liverpool started as favourites but Arsenal won.
  - [Sports Betting Trends](https://www.sportsbettingtrends.co.uk/football/favourite-premier-league/); [Sports and Betting](https://www.sportsandbetting.co.uk/how-often-does-the-favourite-win-the-premier-league/)

### Inferences
- Validate the season simulation over hundreds of simulated seasons. Targets:
  - The champion's median is about 85-90 points, with a tail from 75 to 100.
  - The 17th-placed team's median is about 35 points.
  - The bottom team usually sits around 15-30 points (unsourced).
  - The favourite wins about 40-55% of titles.
- If the favourite wins 80% or more of titles, the engine is too deterministic. If it wins less than 25%, the engine is too random.
- Unsourced, typical PL goal-difference spread: the champion is about +40 to +70 and the bottom club about -40 to -60. Verify with football-data.co.uk tables.

### Gaps
- No sourced goal-difference distributions were found.
- No data was found on the favourite's title rate in other leagues. Bundesliga and Ligue 1 favourites historically win much more often because of Bayern and PSG (unsourced). One-team dominance should be a modelled league trait.

## Injuries: incidence, layoffs and training load

### Takeaway
UEFA's Elite Club Injury Study (ECIS) has found about 8 injuries per 1,000 hours overall, with matches far riskier than training (27.5 vs 4.1 per 1,000 hours). Incidence has fallen about 3% per season over 18 seasons. Muscle injuries are now about 55% of time-loss injuries, and hamstring injuries are the single biggest burden (24% of injuries and 20% of days lost in 2021-22). Most injuries keep a player out for less than 4 weeks. An ACL injury means roughly 7-8 months out at professional level. Sudden spikes in training load raise injury risk.

### Cited Findings
- **ECIS overall rate:** 8.0 injuries per 1,000 hours, with matches at 27.5 and training at 4.1, from an early seven-season analysis. — [BJSM (Ekstrand et al.)](https://bjsm.bmj.com/content/early/2009/06/23/bjsm.2009.060582.full.pdf)
- **18-season trend:**
  - Incidence fell about 3% per season in both training and matches.
  - Ligament injuries decreased.
  - The rate of muscle injuries stayed constant.
  - [PMC8458074 (ECIS 18-year study)](https://pmc.ncbi.nlm.nih.gov/articles/PMC8458074)
- **Women's elite football (UEFA):** 18.4 match injuries vs 4.8 training injuries per 1,000 hours. — [PubMed 38182274](https://pubmed.ncbi.nlm.nih.gov/38182274/)
- **Muscle injuries:** about 55% of all time-loss injuries. — [PMC9985757](https://pmc.ncbi.nlm.nih.gov/articles/PMC9985757)
- **Hamstring injuries:** rose from 12% of injuries (2001-02) to 24% (2021-22), and from 10% to about 20% of all days lost. — [BJSM blog](https://blogs.bmj.com/bjsm/2023/01/20/footballs-burden-hamstring-injuries-in-professional-mens-football-2/); [PubMed 36588400](https://pubmed.ncbi.nlm.nih.gov/36588400/)
- **Hamstring layoff (ECIS 2001-2014):** mean 17 days (SD 21), median 12 days (interquartile range 6-21), range 0-395 days. — [BJSM](https://bjsm.bmj.com/content/50/12/731.full)
- **Severity mix across the 31 most common diagnoses:**
  - 42% mild: median absence of 7 days or less.
  - 56% moderate: median absence of 7-28 days.
  - The remaining roughly 2% are severe, more than 28 days. This share is inferred from the two figures above.
  - [PMC9985757](https://pmc.ncbi.nlm.nih.gov/articles/PMC9985757)
- **ACL rupture:**
  - Professional players in the German ACL registry returned to competition after about 247 days.
  - Reviews cite an average of about 210-220 days.
  - Some PL cases ran about 309-407 days.
  - Performance is reduced after return.
  - [PMC9859836](https://pmc.ncbi.nlm.nih.gov/articles/PMC9859836/); [Football Insider](https://www.footballinsider247.com/the-premier-leagues-toughest-acl-setbacks-five-injuries-that-changed-careers)
- **Training load:**
  - An acute:chronic workload ratio (ACWR, recent training load divided by longer-term average load) of 1.00-1.25 was protective in professional soccer.
  - A meta-analysis suggests keeping the ratio at 0.8-1.3.
  - Spikes above 2.0 were linked to 5-7 times more non-contact injuries in PL players. This is a ResearchGate summary; verify against the paper.
  - Some studies question whether ACWR predicts injury at all.
  - [JSAMS](https://www.jsams.org/article/s1440-2440(16)30230-4/fulltext); [BMC Sports Sci Med Rehabil meta-analysis](https://link.springer.com/article/10.1186/s13102-025-01332-x); [ResearchGate](https://www.researchgate.net/publication/331267557_Spikes_in_acutechronic_workload_ratio_ACWR_associated_with_a_5-7_times_greater_injury_rate_in_English_Premier_League_football_players_a_comprehensive_3-year_study); [ResearchGate semi-pro](https://www.researchgate.net/publication/378767527_The_acutechronic_workload_ratio_and_injury_risk_in_semiprofessional_football_players)

### Inferences
- A per-player-match hazard of about 27.5 per 1,000 hours works out to about 0.041 injuries per 90 minutes per player. That is about 0.9 time-loss injuries per match across both teams (22 players × 1.5 h × 27.5/1,000), most of them minor.
- A squad of 25 players with about 50 match-hours and about 230 training hours per player per season would see about 40-50 time-loss injuries a season. This is in the same range commonly reported by ECIS (about 2 injuries per player per season, unsourced here).
- Severity distribution for the game: about 40% of injuries at 7 days or less, about 55% at 8-28 days and a small tail at more than 28 days. Fixed long-layoff types: ACL at about 6-9 months, with a lingering performance penalty.
- Model fatigue and injury risk as a function of the jump from recent load to chronic load, with a safe band of about 0.8-1.3. Increase non-contact risk sharply when the ratio goes above about 1.5-2.0. Treat this as a gameplay heuristic, since the science is contested.
- Injury rates have fallen over time, so a modern-day sim should not use 2000s rates without scaling them down.

### Gaps
- No full ECIS table of layoff days for each injury type (ankle sprain, groin, MCL, fracture and so on) was retrieved, because the PMC fetch was blocked. Check the UEFA ECIS annual reports on uefa.com.
- No recent figures were found linking congested fixtures (two matches a week) to injury risk.

## Player development: peak ages, decline and academy conversion

### Takeaway
Outfield players generally peak at about 25-28. Wingers and forwards peak and decline earliest; centre-backs and goalkeepers peak later and can stay at their peak until about 31. Very few academy prospects become elite regulars: one cohort study found about 4% reached the top tier. Training with the first team greatly improves conversion.

### Cited Findings
- **Average peak age:** about 25-27 in the major European leagues (Dendir 2016). Midfielders peak at 25-27, and defenders show a flatter age curve. — [PMC6360147 / Frontiers 2019](https://www.doi.org/10.3389/fpsyg.2019.00076); [JSA 2016](https://journals.sagepub.com/doi/full/10.3233/JSA-160021)
- **Goalkeepers and centre-backs:** peak later and can stay at their peak until about 31 (Champions League study, 2019). — [Frontiers in Psychology 2019](https://www.doi.org/10.3389/fpsyg.2019.00076)
- **By position (ESPN analysis):** peak at 25-28 overall. Wingers peak and decline earliest; goalkeepers and centre-backs latest. It warns that "survivorship" bias, where declining players drop out of the data, distorts naive aging curves. — [ESPN](https://global.espn.com/football/story/_/id/37467220/soccer-age-curves-show-goalkeepers-central-defenders-peak-latest)
- **Physical decline:** a 2025 study of physical performance by age in elite football exists, but its figures could not be retrieved. — [PMC12551122](https://pmc.ncbi.nlm.nih.gov/articles/PMC12551122)
- **Academy conversion:**
  - The University of Essex (2024) found 4% of talented teenage academy prospects reached top-tier football, tracked 10 years after their final academy testing.
  - At Athletic Club, 35% of players moved up to the first team became full-time first-team players, compared with 8% of second-team players.
  - Blogs cite about 0.5% of academy entrants overall; this figure is less rigorous.
  - [University of Essex](https://www.essex.ac.uk/news/2024/06/27/just-four-per-cent-of-teenage-academy-players-make-it-to-top-tier-football); [ScienceDirect](https://www.sciencedirect.com/science/article/abs/pii/S1440244023004875); [Academy Parent](https://academyparent.com/data/outcomes/)

### Inferences
- Suggested ability curve for each position, with the age of peak ability:

  | Position | Peak age | Peak lasts until about |
  | --- | --- | --- |
  | Winger | 25-26 | - |
  | Striker | 25-27 | - |
  | Central midfielder | 26-28 | - |
  | Full-back | 25-27 | - |
  | Centre-back | 27-29 | 31 |
  | Goalkeeper | 28-32 | 33-34 |

- Decline should be driven by physical attributes (pace and acceleration first, at about 28 and over). Mental attributes and positioning should hold or improve into the early 30s. The physical-first pattern is unsourced but widely modelled.
- For an academy intake of about 15-20 players a year, a realistic outcome is 0-2 first-team regulars at that club. Fewer than 5% should become top-tier regulars anywhere.
- Higher first-team training exposure should raise the conversion odds.

### Gaps
- No peer-reviewed curve covering every position with numeric decline rates per year was retrieved.
- No data on the spread of potential, meaning how often late bloomers appear.

## Management games in 2026: Football Manager 26/27, EA FC career mode, and what players value

### Takeaway
- **FM26 (November 2025):** the first Unity-engine entry after FM25 was cancelled, and the worst-received in the series. Critics praised the match engine and tactics but panned the UI, bugs and missing features. Steam reviews fell to "Mostly Negative" (about 22% at one point).
- **FM27 (10 November 2026):** reviewed as a comeback, with an OpenCritic Top Critic Average of about 82. Praise centres on the reworked UI and the new "Tactical Effectiveness" feedback. Players are split on the match engine (defending, crosses, offside goals).
- **EA FC 26 career mode:** added a manager job market, extra simulated leagues and "Authentic" physics gameplay. Reviewers called it the same core experience with novelty features, and criticised monetisation pressure.
- **What players value:** surveys and reviews show they prize the match engine, tactics and realistic transfers and AI over presentation.

### Cited Findings
- **FM26 launch and reception:**
  - Long development during the move to the Unity engine, and FM25 was cancelled.
  - Holds the series' lowest Metacritic score.
  - International management was planned but missing at launch.
  - OpenCritic Top Critic Average 71 and Metacritic about 72.
  - [Wikipedia: FM26](https://en.wikipedia.org/wiki/Football_Manager_26); [OpenCritic](https://opencritic.com/game/19479/-)
- **FM26 Steam score:** "Mostly Negative" after about 3,900 reviews; a 22% Steam user score was reported. — [OpenCritic news](https://opencritic.com/news/23193/football-manager-26-now-has-mostly-negative-reviews-on-steam); [PCGamesN](https://www.pcgamesn.com/football-manager-26/steam-score-criticism); [PC Gamer](https://www.pcgamer.com/games/sim/football-manager-26-launches-straight-into-a-relegation-battle-as-steam-reviews-plummet-to-mostly-negative-been-playing-since-1993-and-this-is-the-worst-one)
- **FM26 praise:**
  - Match engine called the "best in series history".
  - Tactics improved.
  - [Planet Football](https://www.planetfootball.com/latest/football-manager-26-reviews-verdict-critics); [TechRadar](https://www.techradar.com/gaming/football-manager-26-review)
- **FM26 criticism:**
  - UI "change for the sake of change" (GameSpot via aggregator).
  - TechRadar called it "a buggy, feature-barren, poor excuse for a full-priced video game launch" and "essentially a beta for FM27".
  - Users said in-match data was thin, with no pass networks or heat maps (a user quote).
  - [TechRadar](https://www.techradar.com/gaming/football-manager-26-review); [Footballtransfers](https://www.footballtransfers.com/us/transfer-news/uk-premier-league/2025/11/football-manager-26-is-one-of-the-worst-rated-games-ever-on-steam-platform)
- **FM26 women's football:** a first for the series. The women's database is smaller; in England only WSL 1 and 2 are included, versus six men's divisions. — [Forbes](https://www.forbes.com/sites/barrycollins/2025/10/16/a-day-with-football-manager-26--what-does-it-play-like/); [Goal](https://www.goal.com/en-gb/lists/football-manager-26-women-football-sports-interactive-biggest-female-database-in-gaming/blt89a3844353837d83)
- **FM27 announcement and release:**
  - Announced 27 August 2026.
  - Released 10 November 2026 on PC (Steam, Epic, Microsoft Store and Game Pass), PS5 and Xbox Series, and on mobile through Netflix.
  - Priced at £49.99, with a "Launch Preview" early-access period.
  - [Gematsu](https://www.gematsu.com/2026/09/football-manager-27-launches-november-10-for-ps5-xbox-series-pc-ios-and-android); [Gamespress](https://www.gamespress.com/Football-Manager-27-Launches-Across-Platforms-from-10-November); [Automaton](https://automaton-media.com/articles/newsjp/20260828-463826/)
- **FM27 reception:**
  - OpenCritic Top Critic Average 82, with 64% of critics recommending it.
  - Cubed3 and IGN Italy scored it 8/10; Digitec 3/5; games.gg 8/10.
  - Criticisms: AI defensive decisions, missing analytical tools, crashes, a match engine that "still needs a bit more work", and features from older entries still missing.
  - [OpenCritic](https://opencritic.com/game/21676/view); [games.gg](https://games.gg/football-manager-27/review/); [Cubed3](https://www.cubed3.com/games/reviews/pc/football-manager-2027); [Digital Citizen](https://www.digitalcitizen.life/football-manager-2027-review-improved-tactics-and-smoother-gameplay-deliver-a-strong-comeback/)
- **FM27 praise:**
  - "Tactical Effectiveness" feedback, which one reviewer called almost a difficulty setting.
  - Full-screen, easier-to-navigate UI.
  - Crowd and weather effects.
  - Animations that hint at player attributes.
  - A new multiplayer "Shuffle Draft" mode and "Tweaks".
  - [TheGamer](https://www.thegamer.com/football-manager-27-review/); [TheSixthAxis](https://www.thesixthaxis.com/2026/11/26/football-manager-27-review-fm27/); [PC Gamer](https://www.pcgamer.com/games/sports/football-manager-27-review/); [ButWhyTho](https://butwhytho.net/2026/11/football-manager-27-review/)
- **FM27 player complaints:**
  - Match engine regressions in defending, crosses and offside goals.
  - These are user opinions from Steam and the official forum.
  - [Steam negative reviews](https://steamcommunity.com/app/4530370/negativereviews/?l=english&browsefilter=toprated); [SI forum](https://community.sports-interactive.com/forums/topic/612416-the-official-fm27-feedback-thread/page/25/)
- **EA FC 26 career mode features (EA's own claims):**
  - "Manager Live" hub with timed "what if" challenges tied to the Season Pass.
  - A Manager Market: managers can be poached, sacked or leave.
  - Up to five extra simulated leagues.
  - Historical player stats from the previous season.
  - An "Authentic" preset with physics-based rebounds and blocks.
  - 13 player-career archetypes.
  - [EA Career Mode Deep Dive](https://www.ea.com/en/games/ea-sports-fc/fc-26/news/pitch-notes-fc26-career-mode-deep-dive)
- **EA FC 26 reception:**
  - Career mode is "fundamentally the same experience"; new features add novelty but "do little to make Career Mode feel truly fresh" (Tom's Guide).
  - The Authentic gameplay made career matches more realistic.
  - AOL criticised the pull to spend money even in offline Career Mode.
  - [Tom's Guide](https://www.tomsguide.com/gaming/ea-sports-fc-26-review); [AOL](https://www.aol.com/articles/ea-sports-fc-26-review-160000595.html)
- **Long-running career-mode complaints:** repetitive generated youth-player names (FC 25). — [Steam FC25 thread](https://steamcommunity.com/app/2669320/discussions/0/4845400193810803555)
- **What FM players want:**
  - Smarter AI interactions and more realistic transfers and negotiation top the FM26 wishlists ("transfers are the beating heart... but too often feel clunky").
  - A DoctorBenjy survey found the match engine, tactics and realism matter far more than presentation.
  - Built-in modding and editors are requested.
  - In a VideoGamer poll, sponsorship negotiation ranked first; competitive online play drew only 0.67% of votes.
  - These are informal polls.
  - [VideoGamer wishlist](https://www.videogamer.com/features/the-ultimate-football-manager-2026-wishlist-what-everyone-wants-from-fm26); [Ingenuity Fantasy](https://ingenuityfantasy.com/?p=5207); [VideoGamer poll](https://www.videogamer.com/?p=1162178); [FM Scout](https://www.fmscout.com/a-fm26-features-we-want-to-see.html)

### Inferences
- **Lessons for an original game:**
  1. Ship a fast, dense, keyboard-friendly UI. Information density matters, and FM26's redesign was the biggest single source of backlash.
  2. Do not launch with features that players expect missing, such as international management and in-match analytics (heat maps, pass maps, xG timelines).
  3. Tactical feedback that explains why a tactic is or is not working, like FM27's Tactical Effectiveness, is valued highly.
  4. The match engine must produce believable defending, crossing and offside outcomes, and its stats should match the benchmarks above.
  5. Transfers, negotiations and AI squad-building must feel realistic.
  6. Avoid monetisation in single-player modes.
  7. Generate varied youth-player names and nationalities.
  8. A dynamic manager job market (sackings, poaching) and multiple simulated leagues add realism.
  9. Modding and editor support is a community favourite.
- Use generic descriptions only. Avoid FM's named features and attribute scales, and real licensed data.

### Gaps
- No current Steam user score was found for FM27.
- No detailed scored reviews from Eurogamer, IGN or PC Gamer were retrieved for FM27, because fetches were blocked.
- No found sources specifically on FM's data hub, press conferences or set-piece-creator reception in FM26/27.
- No EA FC 27 career-mode information was found. FC 27 would typically launch in September 2026, but this was not verified in this pass.
