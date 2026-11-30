41443110 四資工一甲 吳承洋
-
作業三:Chain 與環狀串列多項式
-
1.解題說明
-
**問題描述:**

依序實作下列類別,並用它們完成以環狀串列表示的多項式:

1. **`ChainNode<T>`**:鏈結串列的節點,存放一筆資料 `data` 與指向下一個節點的 `link`。`data`、`link` 為 private,以 `friend` 開放給 `Chain<T>`、`ChainIterator<T>` 與 `Polynomial`。
2. **`Chain<T>`**:單向鏈結串列,private 成員為 `first`、`last` 兩個指標,提供:
   * `InsertFront / InsertBack / DeleteFront / IsEmpty`
   * `Concatenate(b)`:把 b 接在後面,b 變空
   * `Reverse()`:反轉串列
   * 拷貝建構子、`operator=`、解構子(深層複製)
   * `Begin()` / `End()`:回傳 iterator
3. **`ChainIterator<T>`**:迭代器,包住一個 `current` 指標,重載 `*`、`->`、前置與後置 `++`、`==`、`!=`,使下列寫法成立:
   ```cpp
   Chain<int>::iterator xHere = x.Begin();
   Chain<int>::iterator xEnd  = x.End();
   for (; xHere != xEnd; ++xHere) cout << *xHere << ' ';
   ```
4. **`Polynomial<T>`(環狀串列表示法)**:每個節點存一項 `Term{coef, exp}`,依指數由大到小串成環狀,並多一個 **header node**(`exp = -1`)。重載 `+`、`-`、`*`、`<<`、`>>`,並提供 `Evaluate(x)`。
5. **Available List(加分)**:把不用的節點回收到 `av` 串列,下次需要節點時先從 `av` 取,沒有才 `new`。

**解題策略:**

1. **Chain 同時記錄 `first` 與 `last`**:`InsertBack` 與 `Concatenate` 不必從頭走到尾,都是 O(1)。
2. **Iterator 以 `nullptr` 作為 `End()`**:`++` 走過最後一個節點後 `current` 變成 0,剛好等於 `End()`,所以 `for (; it != End; ++it)` 能正確結束。
3. **Reverse 用三指標 `prev / cur / next`**:一次掃描,逐個把 `link` 反向,最後交換 `first` 與 `last`。
4. **環狀串列加上 header node 當哨兵**:
   * header 的 `exp = -1`,比任何合法指數都小。
   * 做加法時兩個多項式各用一個指標往前走,最後兩邊同時走回 header(`exp` 都是 -1),迴圈即結束,不需要另外處理「某一邊先走完」的情況。
   * 空多項式就是只有 header、`header->link == header`。
5. **加法 = 雙指標合併**:指數相同則係數相加(和為 0 就不新增)、指數較大者先放入結果,時間 O(m+n)。
6. **乘法**:左邊每一項乘整個右多項式得到一個部分積(指數仍由大到小),再用加法累加到結果。
7. **Available List**:
   * `GetNode` 先檢查 `av`,有就取出重用,沒有才 `new`。
   * `Chain::Clear()` 與 `Polynomial` 的解構子只要改幾個指標,就能把**整條**串列一次接回 `av`,是 O(1)。
   * 環狀串列的回收:`t = head->link; head->link = av; av = t;`,這樣連 header 一起整圈還給 `av`。
8. **輸入輸出**:`cin >> p` 先讀項數 n 再讀 n 組 `係數 指數`,順序不拘,由 `NewTerm` 依指數排序並合併同次項;`cout << p` 輸出如 `3x^2 + 2x - 1`。

2.程式實作
-
```cpp
// DS Homework 3: ChainNode / Chain / ChainIterator / Polynomial(circular list) / Available List
#include <iostream>
#include <utility>
using namespace std;

template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;

// ---------------------------------------------------------------- ChainNode
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    template <class U> friend class Polynomial;   // 讓 Polynomial 能直接操作節點
public:
    ChainNode(const T& d = T(), ChainNode<T>* l = 0) : data(d), link(l) {}

    // ---- Available list (bonus)：把用過的節點回收，下次 GetNode 先拿回收的 ----
    static ChainNode<T>* GetNode(const T& d) {
        ChainNode<T>* x;
        if (av) { x = av; av = av->link; x->data = d; x->link = 0; }
        else      { x = new ChainNode<T>(d); allocated++; }
        return x;
    }
    static void RetNode(ChainNode<T>*& x) {   // 回收單一節點，O(1)
        x->link = av; av = x; x = 0;
    }
    static void FreeAvailableList() {         // 程式結束前真正 delete
        while (av) { ChainNode<T>* t = av->link; delete av; av = t; }
    }
    static int Allocated() { return allocated; }   // 累計真正 new 過幾個節點
private:
    T data;
    ChainNode<T>* link;
    static ChainNode<T>* av;
    static int allocated;
};
template <class T> ChainNode<T>* ChainNode<T>::av = 0;
template <class T> int ChainNode<T>::allocated = 0;

// ------------------------------------------------------------ ChainIterator
template <class T>
class ChainIterator {
public:
    ChainIterator(ChainNode<T>* startNode = 0) : current(startNode) {}
    T& operator*()  const { return current->data; }
    T* operator->() const { return &current->data; }
    ChainIterator& operator++()    { current = current->link; return *this; } // 前置
    ChainIterator  operator++(int) { ChainIterator old = *this; current = current->link; return old; } // 後置
    bool operator!=(const ChainIterator& r) const { return current != r.current; }
    bool operator==(const ChainIterator& r) const { return current == r.current; }
private:
    ChainNode<T>* current;
};

// -------------------------------------------------------------------- Chain
template <class T>
class Chain {
public:
    typedef ChainIterator<T> iterator;
    Chain() : first(0), last(0) {}
    Chain(const Chain& o) : first(0), last(0) { for (ChainNode<T>* p = o.first; p; p = p->link) InsertBack(p->data); }
    Chain& operator=(const Chain& o) {
        if (this != &o) { Clear(); for (ChainNode<T>* p = o.first; p; p = p->link) InsertBack(p->data); }
        return *this;
    }
    ~Chain() { Clear(); }

    bool IsEmpty() const { return first == 0; }
    iterator Begin() { return iterator(first); }
    iterator End()   { return iterator(0); }

    void InsertFront(const T& e) {
        ChainNode<T>* n = ChainNode<T>::GetNode(e);
        n->link = first; first = n;
        if (!last) last = n;
    }
    void InsertBack(const T& e) {
        ChainNode<T>* n = ChainNode<T>::GetNode(e);
        if (first) last->link = n; else first = n;
        last = n;
    }
    void DeleteFront() {
        if (!first) return;
        ChainNode<T>* t = first;
        first = first->link;
        if (!first) last = 0;
        ChainNode<T>::RetNode(t);
    }
    void Concatenate(Chain<T>& b) {           // this = this + b, b 變空
        if (!b.first) return;
        if (first) last->link = b.first; else first = b.first;
        last = b.last;
        b.first = b.last = 0;
    }
    void Reverse() {                          // 三指標法 O(n)
        ChainNode<T>*cur = first, *prev = 0;
        last = first;
        while (cur) { ChainNode<T>* nxt = cur->link; cur->link = prev; prev = cur; cur = nxt; }
        first = prev;
    }
    void Clear() {                            // O(1) 把整條鏈接回 available list
        if (first) { last->link = ChainNode<T>::av; ChainNode<T>::av = first; first = last = 0; }
    }
private:
    ChainNode<T> *first, *last;
};

// --------------------------------------------------------------- Polynomial
template <class T>
struct Term {
    T coef; int exp;
    Term(T c = T(), int e = 0) : coef(c), exp(e) {}
};

// 環狀串列 + header node（header 的 exp = -1，當作哨兵）
template <class T>
class Polynomial {
    typedef ChainNode<Term<T> > Node;
public:
    Polynomial() { head = Node::GetNode(Term<T>(0, -1)); head->link = head; }
    Polynomial(const Polynomial& a) {
        head = Node::GetNode(Term<T>(0, -1)); head->link = head;
        Node* tail = head;
        for (Node* p = a.head->link; p != a.head; p = p->link) Attach(p->data.coef, p->data.exp, tail);
    }
    ~Polynomial() {                           // O(1) 整圈（含 header）還給 available list
        Node* t = head->link; head->link = Node::av; Node::av = t; head = 0;
    }
    Polynomial& operator=(const Polynomial& a) {
        if (this != &a) { Polynomial tmp(a); swap(head, tmp.head); }
        return *this;
    }
    Polynomial operator+(const Polynomial& b) const {
        Polynomial c; Node* tail = c.head;
        Node *p = head->link, *q = b.head->link;
        while (true) {
            if (p->data.exp == q->data.exp) {
                if (p->data.exp == -1) break;         // 兩邊都回到 header，結束
                T s = p->data.coef + q->data.coef;
                if (s != T(0)) Attach(s, p->data.exp, tail);
                p = p->link; q = q->link;
            } else if (p->data.exp > q->data.exp) { Attach(p->data.coef, p->data.exp, tail); p = p->link; }
            else                                  { Attach(q->data.coef, q->data.exp, tail); q = q->link; }
        }
        return c;
    }
    Polynomial operator-(const Polynomial& b) const { return *this + b.Negate(); }
    Polynomial operator*(const Polynomial& b) const {
        Polynomial result;
        for (Node* p = head->link; p != head; p = p->link) {
            Polynomial partial; Node* tail = partial.head;
            for (Node* q = b.head->link; q != b.head; q = q->link)
                Attach(p->data.coef * q->data.coef, p->data.exp + q->data.exp, tail);
            result = result + partial;
        }
        return result;
    }
    T Evaluate(const T& x) const {
        T sum = 0;
        for (Node* p = head->link; p != head; p = p->link) {
            T pw = 1; for (int i = 0; i < p->data.exp; i++) pw = pw * x;
            sum = sum + p->data.coef * pw;
        }
        return sum;
    }
    friend istream& operator>>(istream& is, Polynomial& x) {   // 先輸入項數 n，再輸入 n 組 (coef exp)；順序不拘，同次項自動合併
        int n = 0;
        if (!(is >> n)) return is;
        x = Polynomial();
        for (int i = 0; i < n; i++) {
            T c; int e;
            if (!(is >> c >> e)) return is;                 // 讀取失敗：保留 failbit 讓呼叫端判斷
            if (e < 0) { cerr << "exponent must be >= 0, term ignored\n"; continue; }
            x.NewTerm(c, e);
        }
        return is;
    }
    friend ostream& operator<<(ostream& os, const Polynomial& x) {
        if (x.head->link == x.head) return os << "0";
        bool firstTerm = true;
        for (Node* p = x.head->link; p != x.head; p = p->link) {
            T c = p->data.coef; int e = p->data.exp;
            if (!firstTerm) os << (c < 0 ? " - " : " + "); else if (c < 0) os << "-";
            T a = c < 0 ? -c : c;
            if (a != T(1) || e == 0) os << a;
            if (e >= 1) os << "x";
            if (e > 1) os << "^" << e;
            firstTerm = false;
        }
        return os;
    }
private:
    Node* head;
    static void Attach(T c, int e, Node*& tail) {      // 接到尾端並保持環狀
        Node* n = Node::GetNode(Term<T>(c, e));
        n->link = tail->link;   // 指回 header
        tail->link = n; tail = n;
    }
    void NewTerm(T c, int e) {                         // 依指數遞減插入；同次項合併；係數變 0 則刪除
        if (c == T(0)) return;
        Node* prev = head;
        while (prev->link != head && prev->link->data.exp > e) prev = prev->link;
        Node* cur = prev->link;
        if (cur != head && cur->data.exp == e) {
            cur->data.coef = cur->data.coef + c;
            if (cur->data.coef == T(0)) { prev->link = cur->link; Node::RetNode(cur); }
        } else {
            Node* n = Node::GetNode(Term<T>(c, e));
            n->link = cur; prev->link = n;
        }
    }
    Polynomial Negate() const {
        Polynomial r; Node* tail = r.head;
        for (Node* p = head->link; p != head; p = p->link) Attach(-p->data.coef, p->data.exp, tail);
        return r;
    }
};

// --------------------------------------------------------------------- main
template <class T>
void Print(Chain<T>& c) {
    for (typename Chain<T>::iterator it = c.Begin(); it != c.End(); ++it) cout << *it << ' ';
    cout << "\n";
}

int main() {
    // ---- Part 1: Chain 與 ChainIterator ----
    cout << "===== Chain / ChainIterator =====\n";
    Chain<int> x;
    for (int i = 1; i <= 5; i++) x.InsertBack(i * 10);
    x.InsertFront(5);
    Chain<int>::iterator xHere = x.Begin();
    Chain<int>::iterator xEnd  = x.End();
    cout << "x            : ";
    for (; xHere != xEnd; ++xHere) cout << *xHere << ' ';
    cout << "\n";
    x.Reverse();               cout << "Reverse      : "; Print(x);
    Chain<int> y; y.InsertBack(99); y.InsertBack(100);
    x.Concatenate(y);          cout << "Concatenate  : "; Print(x);
    cout << "y is empty   : " << (y.IsEmpty() ? "yes" : "no") << "\n";
    x.DeleteFront();           cout << "DeleteFront  : "; Print(x);
    Chain<int> z(x);           z.InsertBack(-1);
    cout << "copy z       : "; Print(z);
    cout << "x unchanged  : "; Print(x);
    Chain<int> e; e.Reverse(); e.DeleteFront();
    cout << "empty chain  : " << (e.IsEmpty() ? "OK" : "error") << "\n";

    // ---- Part 2: Available list ----
    cout << "\n===== Available List =====\n";
    {
        Chain<int> c;
        for (int i = 0; i < 1000; i++) c.InsertBack(i);
        int base = ChainNode<int>::Allocated();
        for (int i = 0; i < 1000; i++) c.InsertBack(i);
        cout << "build 1000 nodes          : new called " << ChainNode<int>::Allocated() - base << " times\n";
        c.Clear();
        base = ChainNode<int>::Allocated();
        for (int i = 0; i < 1000; i++) c.InsertBack(i);
        cout << "Clear() and build again   : new called " << ChainNode<int>::Allocated() - base << " times\n";
    }

    // ---- Part 3: Polynomial (circular list) ----
    cout << "\n===== Polynomial =====\n";
    Polynomial<int> a, b;
    cout << "A (n, then n pairs of: coef exp): "; cin >> a;
    cout << "B: ";                                  cin >> b;
    int xv; cout << "x: "; cin >> xv;
    if (!cin) { cout << "\ninput format error\n"; return 1; }
    cout << "A(x)   = " << a << "\nB(x)   = " << b
         << "\nA + B  = " << a + b << "\nA - B  = " << a - b
         << "\nA * B  = " << a * b << "\nA(" << xv << ") = " << a.Evaluate(xv) << "\n";

    ChainNode<int>::FreeAvailableList();
    ChainNode<Term<int> >::FreeAvailableList();
    return 0;
}
```

3.效能分析
-

設 Chain 有 n 個節點;`Polynomial` A 有 m 項、B 有 n 項,乘法結果有 k 項。

**Chain / ChainIterator**

|操作|時間複雜度|空間複雜度|說明|
|---|---|---|---|
|`InsertFront`|O(1)|O(1)|改 `first`|
|`InsertBack`|O(1)|O(1)|有 `last` 指標,不必走訪|
|`DeleteFront`|O(1)|O(1)|節點回收到 `av`|
|`Concatenate`|O(1)|O(1)|只接 `last->link = b.first`|
|`Reverse`|O(n)|O(1)|掃描一次,只用 3 個指標|
|拷貝建構子 / `operator=`|O(n)|O(n)|逐節點複製|
|`Clear` / 解構子|O(1)|O(1)|整條串列一次接回 `av`(若用 `delete` 逐點釋放則為 O(n))|
|`Begin / End / ++ / * `|O(1)|O(1)||

**Polynomial(環狀串列)**

|操作|時間複雜度|空間複雜度|說明|
|---|---|---|---|
|`NewTerm`|O(m)|O(1)|從 header 往後找插入位置|
|`operator+`、`operator-`|O(m+n)|O(m+n)|雙指標合併,每個節點只看一次|
|`operator*`|O(m·(n+k))|O(n+k)|m 次「部分積 O(n) + 累加 O(k+n)」;最壞 k = m·n|
|`Evaluate`|O(m·e)|O(1)|e 為最高指數;每項用連乘算 x^exp|
|`operator>>`|O(n²)|O(n)|每項呼叫一次 `NewTerm`|
|`operator<<`|O(m)|O(1)|走訪一圈|
|解構子|O(1)|O(1)|整圈(含 header)接回 `av`|

**Available List 的效益(實測)**

Part 2 的測試先建立 1000 個節點,`Clear()` 之後再建立 1000 個節點,以計數器記錄真正呼叫 `new` 的次數:

|階段|`new` 次數|
|---|---|
|第一次建立 1000 個節點|1000|
|`Clear()` 後再建立 1000 個節點|0|

第二次完全重用回收的節點,省下 1000 次動態配置;而且 `Clear()` 本身是 O(1)。

**空間說明:** 每個節點只多一個指標,整體空間與資料個數成正比,O(n)。環狀多項式每個多項式額外多一個 header 節點。

4.測試與驗證
-

編譯與執行:

```
g++ -std=c++11 -Wall -Wextra -g -fsanitize=address,undefined -o hw3 hw3.cpp
./hw3
```

程式前半段固定測試 Chain 與 Available List;後半段由使用者輸入 A、B 兩個多項式與 x 值。多項式輸入格式:先輸入項數,再輸入每項的「係數 指數」,例如 `3  3 2  2 1  1 0` 代表 3x^2+2x+1。

**Chain / ChainIterator 測試輸出**

```
===== Chain / ChainIterator =====
x            : 5 10 20 30 40 50 
Reverse      : 50 40 30 20 10 5 
Concatenate  : 50 40 30 20 10 5 99 100 
y is empty   : yes
DeleteFront  : 40 30 20 10 5 99 100 
copy z       : 40 30 20 10 5 99 100 -1 
x unchanged  : 40 30 20 10 5 99 100 
empty chain  : OK

===== Available List =====
build 1000 nodes          : new called 1000 times
Clear() and build again   : new called 0 times
```

|# |測試目的|驗證結果|
|---|---|---|
|C1|`InsertFront` + `InsertBack` + iterator 走訪|得到 `5 10 20 30 40 50`,順序正確|
|C2|`Reverse`|`50 40 30 20 10 5`|
|C3|`Concatenate`|y 的 99、100 接在後面,且 y 變空|
|C4|`DeleteFront`|刪掉第一個元素 50|
|C5|拷貝建構子是深層複製|z 多加 -1 後,x 不受影響|
|C6|空串列的邊界情況|空串列 `Reverse`、`DeleteFront` 不當機|
|C7|Available List|重建 1000 節點時 `new` 為 0 次|

**Polynomial 測試案例**

|# |測試目的|輸入 A / B / x|輸出|手算|結果|
|---|---|---|---|---|---|
|1|一般情況|3x^2+2x+1 / x^2-2x+4 / 2|A+B=4x^2+5;A-B=2x^2+4x-3;A*B=3x^4-4x^3+9x^2+6x+4;A(2)=17|2x 與 -2x 抵銷;A(2)=12+4+1=17|正確|
|2|相加完全抵銷|x^2+1 / -x^2-1 / 3|A+B=0;A*B=-x^4-2x^2-1;A(3)=10|(x^2+1)(-x^2-1)=-(x^2+1)^2;A(3)=9+1|正確|
|3|零多項式|0 / 5x^3+2x / 2|A+B=5x^3+2x;A*B=0;A(2)=0|0 加 B 等於 B;0 乘任何數為 0|正確|
|4|亂序輸入與同次項合併|`4  1 0  2 3  4 3  -1 1`(=1+2x^3+4x^3-x) / 1 / 2|A=6x^3-x+1;A+B=6x^3-x+2;A*B=6x^3-x+1;A(2)=47|2x^3+4x^3=6x^3;A(2)=48-2+1=47|正確|
|5|負係數與係數為 ±1|-x^2+x-1 / -x+1 / 2|A+B=-x^2;A*B=x^3-2x^2+2x-1;A(2)=-3|(-x^2+x-1)(-x+1)=x^3-x^2-x^2+x+x-1|正確|
|6|負指數(不合法輸入)|`2  3 3  -1 -1` / 2x / 2|顯示 `exponent must be >= 0, term ignored`,A=3x^3;A*B=6x^4|題目規定指數為非負整數|正確|
|7|大指數(稀疏)|3x^100+1+1 / x^100-3 / 1|A=3x^100+2;A*B=3x^200-7x^100-6;A(1)=5|(3x^100+2)(x^100-3)=3x^200-9x^100+2x^100-6|正確|
|8|輸入格式錯誤|`abc`|顯示 `input format error` 並結束|||正確|

測試 1 的完整輸出:

```
A(x)   = 3x^2 + 2x + 1
B(x)   = x^2 - 2x + 4
A + B  = 4x^2 + 5
A - B  = 2x^2 + 4x - 3
A * B  = 3x^4 - 4x^3 + 9x^2 + 6x + 4
A(2) = 17
```

**記憶體檢查**

以 `-fsanitize=address,undefined` 編譯並執行以上所有測資,AddressSanitizer 與 UndefinedBehaviorSanitizer 皆沒有回報錯誤,程式結束前呼叫 `FreeAvailableList()` 釋放回收串列,也沒有記憶體洩漏。

5.申論以及開發報告
-

**為什麼 Chain 要多存一個 `last` 指標?**

只存 `first` 的話,`InsertBack` 和 `Concatenate` 都要從頭走到尾,是 O(n)。多一個指標就變成 O(1),代價是 `DeleteFront` 刪到空、`Reverse`、`Concatenate` 時要記得同步維護 `last`,這也是最容易出錯的地方。

**為什麼多項式要加 header node?**

沒有 header 時,空多項式、在最前面插入項目都是特例。有 header 之後,空多項式就是 `head->link == head`,每一項都有「前一個節點」可以接,不用特別判斷。再加上 `exp = -1` 當哨兵,加法的迴圈只要判斷「兩邊指數是否同時為 -1」就能結束。

**為什麼用環狀串列?**

最後一個節點指回 header,整個多項式可以從任何節點走完一圈;更重要的是回收時只要改兩個指標,就能把整個多項式一次還給 available list,是 O(1)。

**為什麼要 Available List?**

`new` / `delete` 的成本遠高於改指標。多項式加乘會產生大量暫時物件(例如乘法中的部分積),如果每次都 `new`、`delete`,代價很高;用 available list 重用節點,實測第二輪建立 1000 個節點完全不需要 `new`。

**為什麼要自己寫拷貝建構子、`operator=`、解構子?**

類別裡有指標,編譯器預設的複製只會複製指標,不會複製指向的內容,兩個物件會共用同一批節點,解構時重複釋放。這裡一律做深層複製;`operator=` 用「複製一份暫存物件再交換」的寫法,同時處理了自我賦值。

**已知限制**

1. `Polynomial<int>` 的 `Evaluate` 會因 x^exp 超出 `int` 範圍而溢位(例如 2^100),需要用較大的型別。
2. 若用 `Polynomial<double>`,`coef == 0` 的判斷是浮點數相等比較,運算後可能出現很小但不等於 0 的係數,必要時應改用誤差範圍比較。
3. `Evaluate` 以連乘計算 x^exp,最高指數很大時較慢,可改成 Horner 法。

**心得**

1. 指標操作的重點是「順序」:先把新節點接好,再改原本的連結,順序顛倒就會斷鏈。
2. 邊界情況(空串列、只有一個節點、結果為 0)是最容易漏掉的 bug 來源,所以測試案例刻意包含這些情況。
3. 用 sanitizer 編譯執行能快速抓出未定義行為與記憶體問題,這次也因此發現 `int` 在大指數下溢位的限制。
