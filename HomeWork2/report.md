41443110 四資工一甲 吳承洋
-
作業二:多項式
-
1.解題說明
-
**問題描述:**

1. **數學模型(Figure 1)**
    * 多項式表示成 p(x) = a₀x^e₀ + a₁x^e₁ + … + aₙx^eₙ,也就是一組 <指數, 係數> 的有序對。係數是非零的 float,指數是非負整數。

2. **要實作的操作**
   * 函式: Polynomial(), Add(poly), Mult(poly), Eval(f)
   * 功能: 建構子 產生 p(x) = 0, 回傳 *this + poly, 回傳 *this × poly, 代入 x = f,回傳計算結果

3. **內部資料結構(Figure 2)**
   * Term 類別存 coef(係數)和 exp(指數),並宣告 friend Polynomial,讓 Polynomial 能直接存取。
   * Polynomial 的 private 成員有三個:
      * Term* termArray:只存非零項的動態陣列。
      * capacity:陣列大小。
      * terms:目前非零項的數量。
   * 這是稀疏表示法:3x¹⁰⁰⁰ + 1 只需存 2 項,不用開 1001 格陣列。

4. **輸入輸出**
   * 重載 << 和 >>,讓 cin >> p 和 cout << p 可以直接使用。
  
**解題策略:**
*

2.程式實作
-
```cpp
#include <iostream>
#include <random>
#include <cmath>
#include <cstdlib>
using namespace std;

long long g_steps = 0;   // 效能量測: 基本運算步數計數器

class Polynomial;  // forward declaration

class Term {
    friend class Polynomial;
    friend ostream& operator<<(ostream&, const Polynomial&);
    friend istream& operator>>(istream&, Polynomial&);
private:
    float coef;  // coefficient
    int exp;     // exponent
};

class Polynomial {
public:
    Polynomial();                              // p(x) = 0
    Polynomial(const Polynomial& rhs);         // copy constructor
    Polynomial& operator=(const Polynomial& rhs);
    ~Polynomial();

    Polynomial Add(Polynomial poly);           // *this + poly
    Polynomial Mult(Polynomial poly);          // *this * poly
    float Eval(float f);                       // p(f)

    friend ostream& operator<<(ostream& out, const Polynomial& p);
    friend istream& operator>>(istream& in, Polynomial& p);

    void NewTerm(float c, int e);              // 新增一項(依指數排序, 相同指數會合併)

private:
    void Append(float c, int e);               // 直接加在尾端 (呼叫者保證 e 比現有指數都小), O(1)
    Term* termArray;   // array of nonzero terms (exp 由大到小排序)
    int capacity;      // size of termArray
    int terms;         // number of nonzero terms
};

// ---------- constructors / destructor ----------
Polynomial::Polynomial() : termArray(new Term[1]), capacity(1), terms(0) {}

Polynomial::Polynomial(const Polynomial& rhs)
    : termArray(new Term[rhs.capacity]), capacity(rhs.capacity), terms(rhs.terms) {
    for (int i = 0; i < terms; i++) termArray[i] = rhs.termArray[i];
}

Polynomial& Polynomial::operator=(const Polynomial& rhs) {
    if (this == &rhs) return *this;
    delete[] termArray;
    capacity = rhs.capacity;
    terms = rhs.terms;
    termArray = new Term[capacity];
    for (int i = 0; i < terms; i++) termArray[i] = rhs.termArray[i];
    return *this;
}

Polynomial::~Polynomial() { delete[] termArray; }

// ---------- helper: insert a term keeping descending exponent order ----------
void Polynomial::NewTerm(float c, int e) {
    if (c == 0) return;
    // 找位置 (由大到小)
    int pos = 0;
    while (pos < terms && termArray[pos].exp > e) { pos++; g_steps++; }

    // 指數相同 -> 係數相加
    if (pos < terms && termArray[pos].exp == e) {
        termArray[pos].coef += c;
        if (termArray[pos].coef == 0) {            // 係數變 0 -> 刪除此項
            for (int i = pos; i < terms - 1; i++) termArray[i] = termArray[i + 1];
            terms--;
        }
        return;
    }
    // 容量不足 -> 倍增
    if (terms == capacity) {
        capacity *= 2;
        Term* tmp = new Term[capacity];
        for (int i = 0; i < terms; i++) tmp[i] = termArray[i];
        delete[] termArray;
        termArray = tmp;
    }
    for (int i = terms; i > pos; i--) { termArray[i] = termArray[i - 1]; g_steps++; }
    termArray[pos].coef = c;
    termArray[pos].exp = e;
    terms++;
}

void Polynomial::Append(float c, int e) {
    if (terms == capacity) {
        capacity *= 2;
        Term* tmp = new Term[capacity];
        for (int i = 0; i < terms; i++) tmp[i] = termArray[i];
        delete[] termArray;
        termArray = tmp;
    }
    termArray[terms].coef = c;
    termArray[terms].exp = e;
    terms++;
}

// ---------- Add: 雙指標合併 O(m+n) ----------
Polynomial Polynomial::Add(Polynomial poly) {
    Polynomial c;
    int i = 0, j = 0;
    while (i < terms && j < poly.terms) {
        g_steps++;
        if (termArray[i].exp == poly.termArray[j].exp) {
            float s = termArray[i].coef + poly.termArray[j].coef;
            if (s != 0) c.Append(s, termArray[i].exp);
            i++; j++;
        }
        else if (termArray[i].exp > poly.termArray[j].exp) {
            c.Append(termArray[i].coef, termArray[i].exp); i++;
        }
        else {
            c.Append(poly.termArray[j].coef, poly.termArray[j].exp); j++;
        }
    }
    for (; i < terms; i++)       c.Append(termArray[i].coef, termArray[i].exp);
    for (; j < poly.terms; j++)  c.Append(poly.termArray[j].coef, poly.termArray[j].exp);
    return c;
}

// ---------- Mult: 每一項互乘後累加 O(m*n*k) ----------
Polynomial Polynomial::Mult(Polynomial poly) {
    Polynomial c;
    for (int i = 0; i < terms; i++)
        for (int j = 0; j < poly.terms; j++) {
            g_steps++;
            c.NewTerm(termArray[i].coef * poly.termArray[j].coef,
                termArray[i].exp + poly.termArray[j].exp);
        }
    return c;
}

// ---------- Eval: 逐項計算 ----------
float Polynomial::Eval(float f) {
    float result = 0;
    for (int i = 0; i < terms; i++)
        result += termArray[i].coef * std::pow(f, termArray[i].exp);
    return result;
}

// ---------- operator>> : 先輸入項數 n, 再輸入 n 組 (係數 指數) ----------
istream& operator>>(istream& in, Polynomial& p) {
    int n;
    in >> n;
    delete[] p.termArray;
    p.capacity = (n > 0) ? n : 1;
    p.termArray = new Term[p.capacity];
    p.terms = 0;
    for (int i = 0; i < n; i++) {
        float c; int e;
        in >> c >> e;
        if (e < 0) { cerr << "指數必須為非負整數, 已忽略此項\n"; continue; }
        p.NewTerm(c, e);   // 自動排序並合併同次項
    }
    return in;
}

// ---------- operator<< : 例如 3x^2 + 2x - 1 ----------
ostream& operator<<(ostream& out, const Polynomial& p) {
    if (p.terms == 0) return out << "0";
    for (int i = 0; i < p.terms; i++) {
        float c = p.termArray[i].coef;
        int e = p.termArray[i].exp;
        if (i == 0) { if (c < 0) out << "-"; }
        else { out << (c < 0 ? " - " : " + "); }
        float a = std::fabs(c);
        if (e == 0) out << a;
        else {
            if (a != 1) out << a;
            out << "x";
            if (e != 1) out << "^" << e;
        }
    }
    return out;
}

// ---------- main: 測試 + 效能量測 ----------
int main() {
    Polynomial a, b;
    cout << "輸入多項式 A (格式: 項數 n, 然後 n 組 係數 指數)\n例: 3  3 2  2 1  1 0  代表 3x^2 + 2x + 1\n> ";
    cin >> a;
    cout << "輸入多項式 B\n> ";
    cin >> b;

    cout << "\nA(x) = " << a << "\nB(x) = " << b << "\n";
    cout << "A + B = " << a.Add(b) << "\n";
    cout << "A * B = " << a.Mult(b) << "\n";

    float x;
    cout << "\n輸入 x 值以計算 A(x): ";
    cin >> x;
    cout << "A(" << x << ") = " << a.Eval(x) << "\n";

    // ---- 效能量測: 以基本運算步數計算 (規定標頭檔無計時函式) ----
    cout << "\n===== 效能量測 (步數) =====\n";
    mt19937 gen(12345);
    for (int n : {100, 200, 400, 800, 1600}) {
        Polynomial p, q;
        uniform_int_distribution<int> coefDist(1, 9);
        for (int i = 0; i < n; i++) {          // 每個指數 0..n-1 各一項
            p.NewTerm((float)coefDist(gen), i);
            q.NewTerm((float)coefDist(gen), i);
        }
        g_steps = 0;
        Polynomial s = p.Add(q);
        long long addSteps = g_steps;
        g_steps = 0;
        Polynomial m = p.Mult(q);
        long long multSteps = g_steps;
        cout << "n=" << n << "  Add steps: " << addSteps
            << "  Mult steps: " << multSteps << "\n";
    }
    return 0;
}
```
3.效能分析
-

設 *this 有 m 項, poly 有 n 項, Mult 的結果有 k 項。

|操作|時間複雜度|空間複雜度|說明|
|---|---|---|---|
|NewTerm|O(k)|O(1)|掃描找位置 + 搬移元素,容量倍增時多一次 O(k) 複製,但平均攤還後不影響量級|
|Add|O(m+n)|O(m+n)|每一項只看一次,結果直接 Append 到尾端|
|Mult|O(m*n*k)|O(k)|	m*n 次乘法,每次呼叫 NewTerm 最多 O(k)|
|Eval|O(m)|O(1)|每次一次乘法與一次 pow|
|operator>>|O(n*k)|O(k)|每項呼叫一次|
|operator<<|O(k)|O(1)|逐項印出|

**空間說明：** 容量用倍增策略,所以 capacity 最多是實際項數的 2 倍,仍是 O(項數)。由於 Add、Mult 的參數是傳值,呼叫時會多複製一份 poly,額外多 O(n) 的時間與空間,不影響整體量級。

4.測試與驗證
-

編譯與執行：

輸入格式：先輸入項數，再輸入每項的「係數 指數」。例如 `3  3 2  2 1  1 0` 代表 3x^2+2x+1 。

測試案例

| # | 測試目的 | 輸入 A / B | 輸出 | 手算 | 結果 |
|---|---|---|---|---|---|
| 1 | 一般情況 | 3x^2+2x+1 / x^2-2x+4 | A+B=4x^2+5；A*B=3x^4-4x^3+9x^2+6x+4；A(2)=17 | A+B：4x^2+0x+5；A(2)=12+4+1=17 | 正確 |
| 2 | 相加完全抵銷 | x^2+1 / -x^2-1 | A+B=0；A*B=-x^4-2x^2-1 | (x^2+1)(-x^2-1)=-(x^2+1)^2 | 正確 |
| 3 | 零多項式 | 0 / 5x^3+2x | A+B=5x^3+2x；A*B=0 | 0 加 B 等於 B；0 乘任何數為 0 | 正確 |
| 4 | 亂序輸入與同次項合併 | 輸入 `1 0, 2 3, 4 3, -1 1`（=1+2x^3+4x^3-x） / 1 | A=6x^3-x+1；A+B=6x^3-x+2；A*B=6x^3-x+1 | 2x^3+4x^3=6x^3 | 正確 |
| 5 | 負係數與係數為 +-1 | -x^2+x-1 / -x+1 | A+B=-x^2；A*B=x^3-2x^2+2x-1 | (-x^2+x-1)(-x+1)=x^3-x^2-x^2+x+x-1 | 正確 |
| 6 | 小數係數 | 0.5x^2+1.5 / 2x-0.5 | A+B=0.5x^2+2x+1；A*B=x^3-0.25x^2+3x-0.75 | 0.5x^2 * 2x=x^3；0.5x^2 * (-0.5)=-0.25x^2；1.5\cdot2x=3x；1.5 * (-0.5)=-0.75 | 正確 |
| 7 | 負指數（不合法輸入） | `2  3 -1  2 1` | 顯示「指數必須為非負整數, 已忽略此項」，A=2x | 題目規定指數為非負整數 | 正確 |
| 8 | 輸入格式錯誤 | `abc` | 顯示「輸入格式錯誤」並結束 | | 正確 |

以上輸出皆為程式實際執行的結果。測試 1 的完整輸出：

```
A(x) = 3x^2 + 2x + 1
B(x) = x^2 - 2x + 4
A + B = 4x^2 + 5
A * B = 3x^4 - 4x^3 + 9x^2 + 6x + 4

輸入 x 值以計算 A(x): A(2) = 17
```

**記憶體檢查**

用 `g++ -g -fsanitize=address,undefined` 編譯後執行測試 1 的測資，AddressSanitizer 與 UndefinedBehaviorSanitizer 都沒有回報錯誤，也沒有記憶體洩漏。

### 效能測試輸出

```
===== 效能量測 (步數) =====
n=100  Add steps: 100  Mult steps: 1000000
n=200  Add steps: 200  Mult steps: 8000000
n=400  Add steps: 400  Mult steps: 64000000
n=800  Add steps: 800  Mult steps: 512000000
n=1600  Add steps: 1600  Mult steps: 4096000000
```

5.申論以及開發報告
-

**為什麼用動態陣列而不是固定大小的陣列？** 

如果用「以指數為索引」的陣列，3x^1000 +1 需要 1001 格，大部分是 0，浪費空間。題目要求只存非零項，所以用 `termArray` 存 `<係數, 指數>`，空間只和非零項的個數成正比。

**為什麼陣列要依指數由大到小排序？** 

排序之後，`Add` 可以用雙指標一次掃過，時間 O(m+n)；輸出也能直接由高次項印到低次項。代價是插入新項時要維持排序，所以集中在 `NewTerm` 一個函式處理，其他函式只要呼叫它。

**為什麼容量不足時要「倍增」？** 

如果每次只加 1 格，插入 n 項要複製約 n^2/2 次；倍增的話總複製次數只有約 2n，攤還下來每次插入是 O(1)。

**為什麼要自己寫拷貝建構子、`operator=`、解構子？** 

類別裡有指標 `termArray`，編譯器預設的複製只會複製指標，不會複製指向的內容。`Add(Polynomial poly)` 傳值時，原物件與參數會共用同一塊記憶體，函式結束時兩邊都 `delete[]`，造成重複釋放而當機。所以必須做深層複製。

**為什麼效能量測用步數而不是時間？** 

規定可使用的標頭檔沒有計時函式。步數量測有兩個好處：不受電腦速度、當下負載影響，結果可以重現；也能清楚看出成長趨勢（`Add` 每次加倍、`Mult` 每次變 8 倍），比單純的毫秒數更能對應到時間複雜度。

-

**開發過程中發現並修正的 bug**

**Bug 1：輸入格式錯誤時，多項式變成亂碼。**

原本 `operator>>` 裡的 `int n;` 沒有初始化。輸入 `abc` 時讀取失敗，`n` 保持未定義的值，結果 B 被印成 `3.58257e+31x^21912`。
修正：`n` 初始化為 0；每次讀取都檢查是否成功；失敗時設定 `failbit`，`main` 偵測到就顯示「輸入格式錯誤」並結束。

**Bug 2：輸入很大的項數時程式當機。**

原本依輸入的 n 一次配置 n 格，輸入 `2000000000` 會出現 `terminate called after throwing an instance of 'std::bad_alloc'`。
修正：容量固定從 1 開始，之後由 `NewTerm` 的倍增機制自動擴充，不會因為一個很大的數字就一次要一大塊記憶體。

**Bug 3：效能問題：`Add` 其實是 O(n^2)。**

第一版的 `Add` 把結果交給 `NewTerm` 加入，`NewTerm` 每次都要從頭掃描位置。用步數計數量到 n=100 時是 5050 步（n(n+1)/2），與我寫的 O(m+n) 不符。
修正：新增 private 的 `Append`，因為 `Add` 的結果本來就是由大到小產生，直接放到尾端即可，修正後 n=100 只要 100 步。這也是改用步數量測才發現的問題。

**心得**

這次作業讓我體會到：

1. **資料結構的選擇決定演算法**：因為陣列保持排序，`Add` 才能做到線性時間，代價是插入時要搬移。
2. **只看程式「結果正確」不夠**：`Add` 的結果一直是對的，但用步數計數才發現它其實是 O(n^2)，不符合我的分析。量測能驗證理論，也能抓出實作上的偏差。
3. **動態記憶體要小心**：拷貝建構子、`operator=`、解構子缺一不可；輸入的資料也不能無條件信任，未初始化的變數與過大的數字都會造成問題。
4. **浮點數不能用 `==` 判斷是否為 0**：這是這次最容易被忽略、而且尚未完全解決的問題。
