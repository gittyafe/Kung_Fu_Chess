# תכנית עבודה: KF Chess ב-C++ ובדפדפן

**היעד:** קישור ציבורי שבו שני אנשים, משני מחשבים, יוצרים חדר עם קוד ומשחקים זה נגד זה בזמן אמת.
אפשר גם לשחק שני שחקנים על מחשב אחד. כל המשחק כתוב ב-C++, עם בדיקות ו-CI.

**מקור:** הפרויקט המקורי ב-Java, במאגר `KF_Chess`. ממנו מגיעים הלוגיקה, הבדיקות (כמפרט) והנכסים.

## הכלים

| תפקיד | כלי |
|---|---|
| שפה | C++20 |
| בנייה | CMake + Ninja |
| קומפיילר במחשב | GCC (WinLibs, כולל GDB) |
| קומפיילר לדפדפן | Emscripten (emsdk) |
| גרפיקה, קלט וצליל | raylib (דרך `FetchContent`) |
| בדיקות | GoogleTest (דרך `FetchContent`) |
| אחסון ושרת משחק | Cloudflare Workers: קבצים סטטיים + Durable Object לכל חדר |
| CI ופרסום | GitHub Actions → `wrangler deploy` |
| סקריפטים | Python |

## ארכיטקטורה

```
דפדפן (המשחק: C++ + raylib → WebAssembly)
   │
   ▼
Cloudflare Worker ──► קבצי המשחק (index.html, .js, .wasm, assets)
   └──► Durable Object לכל חדר
          └──► מנוע המשחק (אותו קוד C++, מקומפל ל-WebAssembly)
```

**העיקרון:** ליבת המשחק (`core`) היא ספרייה בלי שום תלות בגרפיקה.
אותה ספרייה רצה במשחק המקומי, בדפדפן ובשרת. השרת הוא שקובע מה קרה, והשחקנים רק שולחים בקשות.

## מבנה המאגר

```
KF_Chess_Cpp/
├── CMakeLists.txt
├── core/              ← מנוע המשחק (בלי raylib)
│   ├── include/kfchess/
│   │   ├── model/     ← Position, Types, Piece, MovingPiece, Board
│   │   ├── rules/     ← MoveGeometry, MotionValidity
│   │   ├── realtime/  ← RealTimeArbiter
│   │   ├── engine/    ← GameEngine, GameEvents, LocalController
│   │   ├── io/        ← BoardParser, BoardPrinter, BoardLoader, ScriptRunner, StandardBoard
│   │   └── net/       ← Protocol (JSON), OnlineRoom
│   └── src/           ← אותה חלוקה, קבצי .cpp
├── cli/               ← kfchess_cli: מריץ תסריט טקסט בטרמינל
├── game/              ← המשחק עם raylib: ציור, אנימציות, קלט, מסכים
├── tests/             ← GoogleTest, באותה חלוקה כמו core
├── tools/             ← fetch-deps.ps1, סקריפטי Python
├── .deps/             ← ספריות שהורדו מקומית (לא ב-git)
├── assets/            ← pieces/, sounds/, board.csv
├── server/            ← OnlineRoom מאחורי C API, מקומפל ל-WASM בשביל ה-Worker
├── worker/            ← Cloudflare Worker + Durable Object לכל חדר (TypeScript), public/ ו-src/wasm/ נבנים
├── .github/workflows/
├── PLAN.md
└── README.md
```

---

## שלב 0: הכנה (כיום אחד)

- [x] **כלים:** התקנת CMake, Ninja, GCC (WinLibs) ו-emsdk
- [x] **בדיקת סביבה:** "Hello World" שמתקמפל גם כתוכנה רגילה וגם ל-WebAssembly ונפתח בדפדפן
- [x] **נכסים:** להעתיק מהמקור את `pieces/`, `sounds/` ו-`board.csv`
- [ ] **זכויות:** לבדוק שמותר לפרסם את ה-sprites ואת הצלילים
- [ ] **GitHub:** ליצור מאגר ולחבר אותו (`git remote add origin ...`)
- [ ] **Cloudflare:** לפתוח חשבון חינמי

✅ **סיום:** שתי הקומפילציות עובדות, והמאגר מחובר ל-GitHub.

---

## שלב 1: ליבת C++ (שבוע עד שבוע וחצי)

ממירים לפי סדר התלויות, ולכל מחלקה ממירים גם את קובץ הבדיקות שלה ב-GoogleTest:

| # | מחלקות | בדיקות להמרה (מהמקור) | מצב |
|---|---|---|---|
| 1 | `Position`, `State`, `MoveStatus`, `MoveResult` (במקור `MoveRequest`) | `PositionTest` | ✅ |
| 2 | `Piece`, `MovingPiece`, `Color`, `PieceType` | `MovingPieceTest` | ✅ |
| 3 | `Board` | `BoardTest` | ✅ |
| 4 | `MoveGeometry`, `MotionValidity` | `MoveGeometryTest`, `MotionValidityTest` | ✅ |
| 5 | `RealTimeArbiter` | `RealTimeArbiterTest` | ✅ |
| 6 | `GameEngine` (+ `GameEvents`: MoveRecord, CaptureRecord, snapshots) | `GameEngineTest` | ✅ |
| 7 | `BoardParser`, `BoardPrinter`, `BoardLoader`, `ScriptRunner` (+ `LocalController`, `kfchess_cli`) | `BoardParserTest`, `BoardPrinterTest`, `BoardLoaderTest`, `ScriptRunnerTest`, `LocalControllerTest` | ✅ |

`Role` (לבן, שחור או צופה) שייך לחיבור השחקנים ולא למנוע, ולכן עבר לשלב 4.

`PieceFactory` לא הומר: הוא חילק מספרי זיהוי ממונה גלובלי (`static`), כך שכל משחק חדש או בדיקה המשיכו את הספירה מהקודם.
מספרי הזיהוי יינתנו במקום זה בטעינת הלוח (שורה 7), מ-0 בכל לוח.

**החלטות עיצוב (זה מה שמלמד C++):**
- **בעלות על הכלים:** `Board` מחזיק אותם ב-`std::vector<std::unique_ptr<Piece>>`.
  `MovingPiece` שומר רק id ולא מצביע, וכך נמנעים מבאגים של מצביע לכלי שכבר נאכל.
- **טיפוסים במקום `char`:** `char color` ו-`char type` הופכים ל-`enum class Color` ו-`enum class PieceType`.
- **Listeners:** `MoveListener` ו-`CaptureListener` הופכים ל-`std::function`.
- **בלי `synchronized`:** המנוע רץ ב-thread אחד, גם בדפדפן וגם בשרת.
- **שעון משחק פנימי:** `arrivedPiece` במקור משתמש ב-`System.currentTimeMillis()` כדי לרשום את זמן המהלך.
  בגרסת ה-C++ הזמן יבוא משעון המשחק, וכך המנוע יהיה דטרמיניסטי וקל לבדיקה.
- **`tick(ms)`:** `wait_(ms)` מהמקור הופך ל-`tick(ms)`, שמקדם את הזמן ידנית.
  הלולאה של raylib קוראת לו בכל פריים, והשרת קורא לו בטיימר.
- **`core` בלי תלויות:** אסור לה להכיר את raylib, כדי שתוכל לרוץ בשרת.

**משימות:**
- [x] שלד CMake: ספרייה `kfchess_core` ו-GoogleTest דרך `FetchContent`
- [x] מחלקות 1–7 עם הבדיקות שלהן
- [x] כלי CLI (`kfchess_cli`) שמריץ סקריפט משחק

✅ **סיום:** `ctest` עובר כולו, ו-ScriptRunner מריץ משחק בטרמינל.

---

## שלב 2: משחק מקומי עם raylib (שבוע וחצי עד שבועיים)

- [x] **raylib דרך `FetchContent`** (גרסה 6.2, גם דרך `fetch-deps.ps1`): חלון ולולאת משחק שקוראת ל-`tick(dt)` ואז מציירת
- [x] **טעינת נכסים:** טקסטורות לכל כלי ומצב מתוך `assets/pieces`, ובבנייה לדפדפן דרך `--preload-file`
- [x] **אנימציית sprites:** לפי מצב הכלי (`idle`, `move`, `jump`, `short_rest`, `long_rest`), עם `frames_per_sec` ו-`is_loop` מתוך `config.json`
- [x] **תנועה חלקה:** בזמן תנועה, מיקום הכלי מחושב בין המשבצת הנוכחית ל-`targetPos`, לפי `progress` שהמנוע מחזיר בכל snapshot
- [x] **המרת לוגיקת התצוגה מהמקור:** `BoardGeometry` ← `BoardLayout`, `AnimationConfig` ← `SpriteLibrary`, `PieceAnimationTracker` מיותר (ה-`progress` מהמנוע), `ScoreManager` + `GameHistoryManager` ← `GameLog` בליבה (עם בדיקות)
- [x] **קלט, כמו במקור:** לחיצה שמאלית בוחרת כלי ואז יעד, ולחיצה ימנית מקפיצה כלי
- [x] **סימונים:** הכלי הנבחר מודגש, ומחוון זמן מנוחה על כלים שנחים
- [x] **פאנלים:** ניקוד (ערך החומר שנאכל), הכלים שנאכלו ויומן מהלכים לכל שחקן
- [x] **צלילים** (M משתיק): בתחילת משחק, באכילה ובסוף משחק (בדפדפן הם מתחילים רק אחרי הלחיצה הראשונה)
- [x] **מסכים:** מסך פתיחה, מסך ניצחון ו"משחק חדש"
- [x] **שתי בנייות:** `KFChess.exe` למחשב, ו-`.html` + `.js` + `.wasm` + `.data` לדפדפן (בדיקה דרך `web-build` ב-`.claude/launch.json`)

✅ **סיום:** שני שחקנים על מחשב אחד, גם כ-exe וגם בדפדפן.

---

## שלב 3: CI ופרסום ב-Cloudflare (יום–יומיים) ⭐

- [x] **Worker בסיסי:** `worker/wrangler.jsonc` שמגיש את קבצי המשחק כקבצים סטטיים; היעד `web_dist` מכין אותם ב-`worker/public` (נבדק מקומית עם `wrangler dev`)
- [x] **GitHub Actions, משימה 1:** בנייה רגילה והרצת `ctest` (`.github/workflows/ci.yml`)
- [x] **GitHub Actions, משימה 2:** בנייה עם emsdk, ואם הבדיקות עברו, `wrangler deploy` (רק ב-push ל-`main`, ורק כשיש סודות)
- [x] **סודות ב-GitHub:** `CLOUDFLARE_API_TOKEN` ו-`CLOUDFLARE_ACCOUNT_ID`

🌐 **באוויר:** https://play.kf-chess.workers.dev

- [x] **טעינה מהירה:** `tools/shrink_assets.cpp` מקטין תמונות ל-128px וצלילים למונו 22kHz (הורדה של 3.8MB במקום 7.5MB)
- [x] **תג CI ב-README**

✅ **סיום:** קישור ציבורי עם משחק מקומי לשני שחקנים.

---

## שלב 4: משחק אונליין (שבוע וחצי עד שבועיים)

- [x] **ניסוי קטן קודם:** `extern "C"` + `cwrap`, עם `-sMODULARIZE -sEXPORT_ES6 -sENVIRONMENT=web`,
  ו-`instantiateWasm` שמקבל את המודול ש-Wrangler ארז (ב-Workers אסור `eval` ואין הורדת קוד בזמן ריצה).
  בלי `-sASSERTIONS=0` הבדיקות של Emscripten חושבות ש-Worker הוא Node, כי יש בו `process`
- [x] **פרוטוקול JSON** (`core/net/Protocol`, עם nlohmann/json): מהדפדפן `move`, `jump`, `rematch`;
  מהשרת `welcome`, `waiting`, `start`, `state`, `move`, `capture`, `game_over`, `opponent_left`,
  `opponent_back`, `rematch_offer`, `rejected`, `room_full`. קלט שבור מחזיר `nullopt` ולא מפיל את השרת
- [x] **`OnlineRoom` ב-C++:** מושבים, בדיקה שכל שחקן מזיז רק את הכלים שלו, היסטוריה למי שחוזר, ניתוק ו-rematch.
  לא יודע כלום על sockets או שעון אמיתי, ולכן נבדק כולו ב-GoogleTest
- [x] **Durable Object לכל חדר** (`worker/src/Room.ts`): מעביר הודעות וזמן בלבד. במקום `tick` קבוע,
  טיימר אחד עד האירוע הבא (`msUntilNextEvent`), כך שחדר שקט לא עושה כלום
- [x] **קוד חדר:** 4 תווים בלי תווים דומים (בלי I, O, 0, 1), וקישור `?room=K7QF` שנכנס ישר לחדר
- [x] **ניתוק:** 20 שניות לחזור, כמו `DisconnectCountdownManager` במקור, ואחר כך הפסד
- [x] **לקוח:** `Match` עם שני מימושים, `LocalMatch` ו-`OnlineMatch` (WebSocket מ-`emscripten/websocket.h`).
  המצב מהשרת מגיע רק כשמשהו משתנה, והלקוח ממשיך את הטיימרים בעצמו כדי שהתנועה תהיה חלקה.
  לשחור הלוח הפוך
- [x] **בדיקות:** 24 בדיקות C++ חדשות (171 בסך הכול) (פרוטוקול, חדר, מנוע), סקריפט עם שני חיבורים, ומשחק בשתי לשוניות
  עם `wrangler dev`: מהלכים, אכילה, ניתוק וחזרה, ניצחון בניתוק ו-rematch

✅ **סיום:** שני מחשבים משחקים זה נגד זה דרך הקישור הציבורי.

---

## שלב 5: ליטוש לתיק עבודות (2–3 ימים)

- [ ] **README:** GIF בראש הדף, כפתור "Play now", תרשים ארכיטקטורה, הוראות בנייה והסבר על ההחלטות הטכניות
- [x] **מסך פתיחה:** הסבר קצר על החוקים (שחמט בזמן אמת עם זמני מנוחה)
- [ ] **בדיקות אינטגרציה:** תרחישים ב-`tests/scenarios/` (סקריפט + פלט צפוי), ש-CTest מריץ דרך `kfchess_cli`
- [ ] **בדיקות E2E עם Playwright:** הדף נטען בלי שגיאות, משחק שלם בלחיצות, ובשלב 4 שני דפדפנים באותו חדר.
  המשחק חושף `kfchess.state()` כדי שהבדיקה תקרא את הלוח מה-canvas. רץ ב-CI לפני ההעלאה
- [ ] **GitHub Release:** `KFChess.exe` להורדה
- [ ] **הכנה לראיון:** רשימת "שאלות שישאלו אותי", למשל למה `unique_ptr`, איך עובד `RealTimeArbiter`,
  למה השרת קובע, ואיך אותו מנוע רץ גם בדפדפן וגם בשרת

---

## בונוס

- [ ] **בוט יריב ב-C++:**
  - **רמה 1:** מהלך אקראי
  - **רמה 2:** מעדיף אכילות, לפי ערך הכלי
  - **רמה 3:** נמנע ממשבצות מאוימות, ומשתמש בקפיצה (`jump`) כהגנה
  - כולל השהיית תגובה, בדיקות, וכפתור "שחק נגד המחשב"
- [ ] **Python עם nanobind:** הרצת אלפי משחקי בוט מול בוט, כדי לבדוק את המנוע ולאזן את הרמות
- [ ] **תמיכה במגע למובייל**
- [ ] **דומיין משלכם**

---

## זמנים וסיכונים

- **כמה זמן:** כ-6–8 שבועות בחלקיות עד שלב 5. אחרי שלב 3 כבר יש קישור להציג.
- **סיכונים עיקריים:**
  - **התקנת Emscripten על Windows:** לכן היא נבדקת כבר בשלב 0
  - **C++ בתוך Cloudflare Worker:** לכן שלב 4 מתחיל בניסוי קטן
  - **סנכרון זמן בין השרת לשני הלקוחות:** השרת שולח מצב עם זמן, והלקוח מחשב את התנועה ממנו
  - **התרחבות מעבר לתוכנית:** לא נוגעים בבונוס לפני ששלב 5 גמור
