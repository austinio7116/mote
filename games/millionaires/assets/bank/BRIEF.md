# Question bank brief: "We'll Be Millionaires"

A quiz game on a 128x128 pixel screen inside a VR pool/snooker club (CueVR), in the
style of the classic 15-question money-ladder TV quiz (£100 to £1,000,000, safe points
at question 5 and question 10). Players are British-leaning cue-sports fans.
Themes: CUE SPORTS (snooker, English 8-ball/blackball, US pool: 8-ball, 9-ball,
10-ball, straight pool/14.1, one-pocket, bank pool; carom/three-cushion billiards,
English billiards, Chinese heyball, Russian pyramid, plus equipment, rules, history,
players, venues, records, terminology, physics of the game) and about 15% ONLY FOOLS
AND HORSES (the BBC sitcom: characters, episodes, catchphrases, the Trotters,
Peckham, Nelson Mandela House, the Nag's Head, the van, cast, specials).

## File format (one question per line, UTF-8 but ASCII characters ONLY)
    level|question|RIGHT answer|wrong 1|wrong 2|wrong 3|tag
- level: 1..15 (the rung it is asked on).
- The right answer always comes first; the game shuffles the four.
- tag: one of SNK (snooker), POOL (any pool), BIL (English billiards / carom),
  OTH (other cue games, equipment, general), OFAH (Only Fools and Horses).
- Lines beginning with # are comments.

## Hard limits (the screen is tiny)
- Question: at most 88 characters. Each answer: at most 19 characters.
- ASCII only: no £ (write "pounds" if needed), no curly quotes, no accents
  (Ronnie O'Sullivan with a plain ' is fine), no | inside text.
- No "Which of these..." with answers that need long names; use surnames where the
  full name will not fit ("O'Sullivan", "Higgins").

## Quality rules
- EVERY fact must be checked against a reliable source with web search (WPBSA /
  World Snooker Tour, WPA, Wikipedia with citations, BBC, snooker.org, cuetracker,
  official rule books, BBC episode guides for Only Fools). If you cannot confirm a
  fact, DROP the question. A wrong "right answer" is the worst possible defect.
- Exactly one answer is right; the three wrong answers must be plausibly wrong but
  unambiguously wrong (no "both could be right" traps, no trick wording).
- NO time-sensitive facts: never "current", "reigning", "latest", "most recent",
  "how many times has X won" for active players whose tally could change. Fix events
  to a year ("Who won the 1985 World Snooker Championship?"). Records that can still
  be broken must be phrased with a year ("By the end of 2024, ...") or avoided.
- No duplicates or near-duplicates within your file; vary the subjects widely
  (players, rules, history, equipment, venues, terminology, numbers, geography).
- THE PLAYERS ARE A CUE-SPORTS CLUB: people who play pool and snooker every week and
  watch it on TV. Nothing a child or a non-player would know is a question at all
  (no "what colour is the cue ball", "how many reds", "what is a red worth", no
  "who is The Rocket"). Difficulty must match the rung ON THAT SCALE:
  * 1-2: what any regular club player knows -- a rules detail, a famous final, a
    nickname less famous than The Rocket, a standard dimension. Still easy FOR THEM;
    wrong answers plausible, no silly ones.
  * 3-5: a keen follower: champions by year, notable records, finer rule points
    (free ball, miss rule, push out, re-spotted black, jump/masse rules in pool).
  * 6-8: a dedicated fan / club captain: runners-up, scores, venues, ranking-event
    winners, rule-book specifics, equipment specifics, pool's world champions.
  * 9-10: hard even for the club: older history, non-UK events, billiards records.
  * 11-15: experts and historians only, but fair and verifiable.
- Only Fools questions: about 15% of your lines, phrased fairly; at high levels about
  production details, episode specifics, minor characters.

## Output
Write ONLY to the file named in your task. Put a comment line at the top with the
level range. Then, at the end of your report, state how many lines per level you
wrote, and list any facts you were unsure of (you should have dropped them).
