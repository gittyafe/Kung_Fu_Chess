# תכנית עבודה: KF Chess ב-C++ ובדפדפן

**היעד:** קישור ציבורי שבו לוחצים "שחק נגד המחשב" ומשחקים מיד, עם ליבה ב-C++, בדיקות ו-CI.
משחק רשת הוא בונוס.

**מקור:** הפרויקט המקורי ב-Java, במאגר `KF_Chess`. הוא נשאר כמו שהוא, והשרת שלו ישמש בשלב 6 (הבונוס).
המאגר הזה חדש ועצמאי: ליבת C++, לקוח דפדפן, ובהמשך גם הבוט.

## מבנה המאגר

```
KF_Chess_Cpp/
├── cpp/
│   ├── CMakeLists.txt
│   ├── include/kfchess/   ← קבצי .h
│   ├── src/               ← קבצי .cpp
│   ├── tests/             ← GoogleTest
│   ├── cli/               ← ScriptRunner לטרמינל
│   └── wasm/              ← Embind bindings
├── web/
│   ├── index.html
│   ├── js/                ← לולאת משחק, ציור, קלט
│   └── assets/            ← pieces/, sounds/, board.csv (מועתקים מהמקור)
├── .github/workflows/     ← CI ופרסום ל-GitHub Pages
├── PLAN.md
└── README.md
```

---

## שלב 0: הכנה (כיום אחד)

- [ ] **כלים להתקנה:** Visual Studio Build Tools (או MinGW), CMake, Ninja ו-emsdk (Emscripten)
- [ ] **בדיקה שהסביבה עובדת:** "Hello World" שמתקמפל גם כתוכנה רגילה וגם ל-WebAssembly ונפתח בדפדפן
- [x] **נכסים:** להעתיק מהמקור את `pieces/`, `sounds/` ו-`board.csv` אל `web/assets/`
- [ ] **זכויות:** לבדוק שמותר לפרסם את ה-sprites ואת הצלילים
- [ ] **GitHub:** ליצור מאגר ב-GitHub ולחבר אותו (`git remote add origin ...`)

✅ **סיום:** שתי הקומפילציות עובדות, והמאגר מחובר ל-GitHub.

---

## שלב 1: ליבת C++ (שבוע עד שבוע וחצי)

ממירים לפי סדר התלויות, ולכל מחלקה ממירים גם את קובץ הבדיקות שלה ב-GoogleTest:

| # | מחלקות | בדיקות להמרה (מהמקור) |
|---|---|---|
| 1 | `Position`, `State`, `MoveStatus`, `Role` | `PositionTest` |
| 2 | `Piece`, `MovingPiece` | `MovingPieceTest` |
| 3 | `Board` | `BoardTest` |
| 4 | `MoveGeometry`, `MotionValidity` | `MoveGeometryTest`, `MotionValidityTest` |
| 5 | `RealTimeArbiter` | `RealTimeArbiterTest` |
| 6 | `GameEngine` | `GameEngineTest` |
| 7 | `BoardParser`, `BoardPrinter`, `BoardLoader`, `ScriptRunner` | `BoardParserTest`, `BoardPrinterTest`, `ScriptRunnerTest` |

**החלטות עיצוב (זה מה שמלמד C++):**
- **בעלות על הכלים:** `Board` מחזיק אותם ב-`std::vector<std::unique_ptr<Piece>>`.
  `MovingPiece` שומר רק id ולא מצביע, וכך נמנעים מבאגים של מצביע לכלי שכבר נאכל.
- **טיפוסים במקום `char`:** `char color` ו-`char type` הופכים ל-`enum class Color` ו-`enum class PieceType`.
- **Listeners:** `MoveListener` ו-`CaptureListener` הופכים ל-`std::function`.
- **בלי `synchronized`:** בדפדפן יש thread אחד, אז אין צורך בנעילות.
- **שעון משחק פנימי:** `arrivedPiece` במקור משתמש ב-`System.currentTimeMillis()` כדי לרשום את זמן המהלך.
  בגרסת ה-C++ הזמן יבוא משעון המשחק, וכך המנוע יהיה דטרמיניסטי וקל לבדיקה.
- **המנוע כבר מתאים לדפדפן:** `wait_(ms)` מקדם את הזמן ידנית.
  ב-C++ הוא ייקרא `tick(ms)`, וב-JavaScript קוראים לו בכל פריים.

**משימות:**
- [ ] שלד CMake, עם GoogleTest דרך `FetchContent`
- [ ] מחלקות 1–7 עם הבדיקות שלהן
- [ ] כלי CLI שמריץ סקריפט משחק על `board.csv`

✅ **סיום:** `ctest` עובר כולו, ו-ScriptRunner מריץ משחק בטרמינל.

---

## שלב 2: משחק מקומי בדפדפן (שבוע וחצי עד שבועיים)

- [ ] **Embind:** מחלקה `Game` עם `requestMove`, `jump`, `tick` ו-`snapshot`.
  בהתחלה ה-snapshot יוחזר כמחרוזת JSON, שזה הכי פשוט.
- [ ] **לולאת משחק:** `requestAnimationFrame`, שבכל פריים קוראת ל-`tick(dt)` ואז מציירת
- [ ] **ציור הלוח והכלים על Canvas**
- [ ] **אנימציית sprites:** לפי מצב הכלי (`idle`, `move`, `jump`, `short_rest`, `long_rest`), עם `frames_per_sec` ו-`is_loop` מתוך `config.json`
- [ ] **תנועה חלקה:** בזמן תנועה, מיקום הכלי מחושב בין המשבצת הנוכחית ל-`targetPos`
- [ ] **מה ממירים לוגיקה מה-view המקורי:** `PieceAnimationTracker`, `AnimationConfig`, `BoardGeometry`, `ScoreManager`
- [ ] **קלט:** שני שחקנים על אותו מחשב, כמו ב-`LocalController`
- [ ] **פאנלים:** ניקוד, יומן מהלכים, צלילים ומסך "Game Over"

✅ **סיום:** משחק מלא בדפדפן, שרץ משרת מקומי (`emrun`).

---

## שלב 3: בוט יריב ב-C++ (3–5 ימים)

- [ ] **מחלקה `Bot`:** בכל `tick` היא בודקת אילו מהכלים שלה במצב `IDLE`, ובוחרת מהלך דרך `validateMove`
- [ ] **רמות קושי:**
  - **רמה 1:** מהלך אקראי
  - **רמה 2:** מעדיף אכילות, לפי ערך הכלי
  - **רמה 3:** נמנע ממשבצות מאוימות, ומשתמש בקפיצה (`jump`) כהגנה
- [ ] **השהיית תגובה ניתנת להגדרה,** כדי שהבוט יהיה הוגן
- [ ] **בדיקות:** הבוט אף פעם לא שולח מהלך לא חוקי, ורמה 2 תמיד אוכלת כשאפשר
- [ ] **ממשק:** כפתור "שחק נגד המחשב" ובחירת רמה

✅ **סיום:** משחק יחידני מלא.

---

## שלב 4: CI ופרסום (יום–יומיים) ⭐

- [ ] **GitHub Actions, משימה 1:** בנייה רגילה והרצת `ctest`
- [ ] **GitHub Actions, משימה 2:** בניית WebAssembly עם emsdk והעלאה ל-GitHub Pages
- [ ] **תג "tests passing" ב-README**

✅ **סיום:** קישור ציבורי שעובד. מכאן כבר יש מה להציג.

---

## שלב 5: ליטוש לתיק עבודות (2–3 ימים)

- [ ] **README:** GIF בראש הדף, כפתור "Play now", תרשים ארכיטקטורה, הוראות בנייה והסבר על ההחלטות הטכניות
- [ ] **מסך פתיחה:** הסבר קצר על החוקים (שחמט בזמן אמת עם זמני המתנה)
- [ ] **(אופציונלי)** תמיכה במגע למובייל
- [ ] **הכנה לראיון:** רשימת "שאלות שישאלו אותי", למשל למה `unique_ptr`, איך עובד `RealTimeArbiter`, ולמה WebAssembly

---

## שלב 6 (בונוס): משחק רשת

- [ ] **לקוח WebSocket ב-JavaScript** מול שרת ה-Java הקיים (`/chess`), בפרוטוקול הקיים (`LOGIN`, `FIND_MATCH`, `CREATE_ROOM` ...).
  השרת קובע מה קורה במשחק, והלקוח רק מצייר את ה-snapshots שהוא שולח.
- [ ] **אחסון השרת:** ב-Fly.io או ב-Render. זה מסובך, כי ב-`docker-compose` יש גם Postgres, Redis ו-NATS.
- [ ] **בוט בדיקה ב-Python** שמתחבר לשרת כשחקן שני

---

## זמנים וסיכונים

- **כמה זמן:** כ-5–7 שבועות בחלקיות עד שלב 5. אחרי שלב 4 כבר יש קישור להציג.
- **סיכונים עיקריים:**
  - **התקנת Emscripten על Windows:** לכן היא נבדקת כבר בשלב 0
  - **תזמון אנימציות מול המנוע:** מחשבים הכול מ-`targetPos` ומ-`MS_PER_CELL`
  - **התרחבות מעבר לתוכנית:** לא נוגעים בשלב 6 לפני ששלב 5 גמור
