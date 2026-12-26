41443110 四資工一甲 吳承洋
-
作業四:鏈結串列稀疏矩陣
-
1.解題說明
-
**問題描述:**

用課本該節的鏈結串列表示法,實作一套完整的稀疏矩陣運算系統,並包含 Exercise 6 列出的所有函式:`>>`、`<<`、拷貝建構子、`operator=`、解構子、`+`、`-`、`*`、`Transpose`。

* `MatrixNode`:有 `down`、`right`、`head`,再用 `union` 放 `next`(標頭節點)或 `triple`(元素節點)。
* 標頭節點:第 i 個標頭同時是第 i 列和第 i 行的起點,共 max(列數, 行數) 個,用 `next` 串成環狀。
* `headnode`:記錄列數、行數、非零項數。
* available-space list:用 `static` 指標 `av` 回收節點,所有矩陣共用。

**解題策略:**

1. 每一列、每一行都是環狀串列,走回標頭節點就代表結束。
2. 用 `Builder` 依「列優先、行遞增」的順序建立矩陣,並記住每列每行的尾端,新增一項是 O(1)。
3. 值為 0 的項不建節點,所以加減抵銷後不會留下多餘節點。
4. 加減法是逐列的雙指標合併,兩者共用 `AddScaled`,減法把右邊乘上 -1。
5. 乘法是 A 的第 i 列(沿 `right`)和 B 的第 j 行(沿 `down`)做內積。
6. 轉置是依序走訪原矩陣的每一行,當成新矩陣的每一列。
7. `operator=` 先複製一份暫存物件再交換指標。
8. 輸入格式:第一行 `列數 行數`,之後每行 `列 行 值`,索引從 0 開始,空白行或檔案結尾代表結束。
9. 主程式用選單操作,輸入 0 才結束。

2.程式實作
-
```cpp
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>

using namespace std;

struct Triple {
    int row;
    int col;
    double value;
};

// 課本的節點表示法：
// 標頭節點 (head == true) 使用 next；元素節點 (head == false) 使用 triple
struct MatrixNode {
    MatrixNode *down;
    MatrixNode *right;
    bool head;
    union {
        MatrixNode *next;
        Triple triple;
    };
};

class Matrix {
    friend istream &operator>>(istream &is, Matrix &m);
    friend ostream &operator<<(ostream &os, const Matrix &m);

public:
    Matrix();
    Matrix(const Matrix &a);
    Matrix &operator=(const Matrix &a);
    ~Matrix();

    Matrix operator+(const Matrix &b) const;
    Matrix operator-(const Matrix &b) const;
    Matrix operator*(const Matrix &b) const;
    Matrix Transpose() const;

    int Rows() const { return headnode->triple.row; }
    int Cols() const { return headnode->triple.col; }

    static void ReleaseAvailableList();   // 程式結束前歸還記憶體給系統

private:
    MatrixNode *headnode;                 // 記錄列數、行數、非零項數
    static MatrixNode *av;                // available-space list (用 right 串接)

    static MatrixNode *GetNode();
    void Clear();
    Matrix AddScaled(const Matrix &b, double sign) const;

    // 依「列優先、列內行遞增」的順序建立矩陣，每加入一項只需 O(1)
    class Builder {
    public:
        Builder(Matrix &m, int rows, int cols);
        ~Builder();
        void Append(int row, int col, double value);

    private:
        Builder(const Builder &);             // 禁止複製
        Builder &operator=(const Builder &);

        Matrix &target;
        MatrixNode **heads;
        MatrixNode **rowTail;
        MatrixNode **colTail;
    };
};

MatrixNode *Matrix::av = 0;

static bool IsZero(double v) { return fabs(v) <= 1e-12; }

// ---------------- 節點管理 ----------------

MatrixNode *Matrix::GetNode() {
    if (av == 0) return new MatrixNode;
    MatrixNode *x = av;
    av = av->right;
    return x;
}

void Matrix::ReleaseAvailableList() {
    while (av != 0) {
        MatrixNode *x = av;
        av = av->right;
        delete x;
    }
}

// 將所有節點歸還 available-space list，O(rows + cols)
void Matrix::Clear() {
    if (headnode == 0) return;
    MatrixNode *x = headnode->right;      // 第一個標頭節點
    headnode->right = av;
    av = headnode;
    while (x != headnode) {
        MatrixNode *y = x->right;         // 整條環狀列串列一次接到 av
        x->right = av;
        av = y;
        x = x->next;
    }
    headnode = 0;
}

// ---------------- Builder ----------------

Matrix::Builder::Builder(Matrix &m, int rows, int cols) : target(m) {
    target.Clear();
    int p = max(rows, cols);

    MatrixNode *h = GetNode();
    h->head = false;
    h->triple.row = rows;
    h->triple.col = cols;
    h->triple.value = 0;
    h->down = h;
    h->right = h;
    target.headnode = h;

    heads = new MatrixNode *[p];
    rowTail = new MatrixNode *[p];
    colTail = new MatrixNode *[p];

    for (int i = 0; i < p; i++) {
        MatrixNode *x = GetNode();
        x->head = true;
        x->right = x->down = x;
        heads[i] = rowTail[i] = colTail[i] = x;
    }
    for (int i = 0; i < p; i++)
        heads[i]->next = (i + 1 < p) ? heads[i + 1] : h;
    if (p > 0) h->right = heads[0];
}

Matrix::Builder::~Builder() {
    delete[] heads;
    delete[] rowTail;
    delete[] colTail;
}

void Matrix::Builder::Append(int row, int col, double value) {
    if (IsZero(value)) return;
    MatrixNode *x = GetNode();
    x->head = false;
    x->triple.row = row;
    x->triple.col = col;
    x->triple.value = value;

    x->right = heads[row];                // 接到第 row 列尾端
    rowTail[row]->right = x;
    rowTail[row] = x;

    x->down = heads[col];                 // 接到第 col 行尾端
    colTail[col]->down = x;
    colTail[col] = x;

    target.headnode->triple.value += 1;
}

// ---------------- 建構、複製、指定、解構 ----------------

Matrix::Matrix() : headnode(0) {
    Builder builder(*this, 0, 0);
}

Matrix::Matrix(const Matrix &a) : headnode(0) {
    Builder builder(*this, a.Rows(), a.Cols());
    MatrixNode *h = a.headnode->right;
    for (int i = 0; i < a.Rows(); i++, h = h->next)
        for (MatrixNode *x = h->right; x != h; x = x->right)
            builder.Append(i, x->triple.col, x->triple.value);
}

Matrix &Matrix::operator=(const Matrix &a) {
    if (this != &a) {
        Matrix temp(a);
        swap(headnode, temp.headnode);    // 舊節點由 temp 的解構子回收
    }
    return *this;
}

Matrix::~Matrix() { Clear(); }

// ---------------- 輸入、輸出 ----------------

// 第一行：rows cols；之後每行：row col value (索引從 0 開始)
// 遇到空白行或檔案結尾代表矩陣結束
istream &operator>>(istream &is, Matrix &m) {
    string line;
    do {
        if (!getline(is, line)) return is;
    } while (line.find_first_not_of(" \t\r") == string::npos);

    int rows, cols;
    istringstream first(line);
    if (!(first >> rows >> cols) || rows < 0 || cols < 0) {
        is.setstate(ios::failbit);
        return is;
    }

    Matrix temp;
    {
        Matrix::Builder builder(temp, rows, cols);
        int lastRow = -1, lastCol = -1;

        while (getline(is, line)) {
            if (line.find_first_not_of(" \t\r") == string::npos) break;

            istringstream in(line);
            int r, c;
            double v;
            bool ok = static_cast<bool>(in >> r >> c >> v);
            ok = ok && r >= 0 && r < rows && c >= 0 && c < cols && isfinite(v);
            ok = ok && (r > lastRow || (r == lastRow && c > lastCol));
            if (!ok) {
                cerr << "輸入錯誤（格式、範圍或順序）：" << line << '\n';
                is.setstate(ios::failbit);
                return is;
            }
            builder.Append(r, c, v);
            lastRow = r;
            lastCol = c;
        }
    }
    // 讀到檔案結尾是正常結束，只保留 eofbit
    if (is.eof() && !is.bad()) is.clear(ios::eofbit);
    swap(m.headnode, temp.headnode);
    return is;
}

ostream &operator<<(ostream &os, const Matrix &m) {
    streamsize old = os.precision(12);
    os << m.Rows() << ' ' << m.Cols() << '\n';
    MatrixNode *h = m.headnode->right;
    for (int i = 0; i < m.Rows(); i++, h = h->next)
        for (MatrixNode *x = h->right; x != h; x = x->right)
            os << i << ' ' << x->triple.col << ' ' << x->triple.value << '\n';
    os.precision(old);
    return os;
}

// ---------------- 矩陣運算 ----------------

// 回傳 *this + sign * b，逐列合併
Matrix Matrix::AddScaled(const Matrix &b, double sign) const {
    Matrix result;
    if (Rows() != b.Rows() || Cols() != b.Cols()) {
        cerr << "維度不符，無法加減，回傳 0x0 矩陣\n";
        return result;
    }
    Builder builder(result, Rows(), Cols());
    MatrixNode *ha = headnode->right;
    MatrixNode *hb = b.headnode->right;

    for (int i = 0; i < Rows(); i++, ha = ha->next, hb = hb->next) {
        MatrixNode *x = ha->right;
        MatrixNode *y = hb->right;
        while (x != ha || y != hb) {
            int cx = (x != ha) ? x->triple.col : Cols();
            int cy = (y != hb) ? y->triple.col : Cols();
            int c = min(cx, cy);
            double v = 0;
            if (cx == c) { v += x->triple.value; x = x->right; }
            if (cy == c) { v += sign * y->triple.value; y = y->right; }
            builder.Append(i, c, v);
        }
    }
    return result;
}

Matrix Matrix::operator+(const Matrix &b) const { return AddScaled(b, 1.0); }

Matrix Matrix::operator-(const Matrix &b) const { return AddScaled(b, -1.0); }

// A 的第 i 列與 B 的第 j 行做內積
Matrix Matrix::operator*(const Matrix &b) const {
    Matrix result;
    if (Cols() != b.Rows()) {
        cerr << "維度不符，無法相乘，回傳 0x0 矩陣\n";
        return result;
    }
    Builder builder(result, Rows(), b.Cols());
    MatrixNode *ha = headnode->right;

    for (int i = 0; i < Rows(); i++, ha = ha->next) {
        if (ha->right == ha) continue;            // 空列
        MatrixNode *hb = b.headnode->right;
        for (int j = 0; j < b.Cols(); j++, hb = hb->next) {
            MatrixNode *x = ha->right;            // 沿 A 的列走
            MatrixNode *y = hb->down;             // 沿 B 的行走
            double sum = 0;
            while (x != ha && y != hb) {
                if (x->triple.col < y->triple.row) {
                    x = x->right;
                } else if (x->triple.col > y->triple.row) {
                    y = y->down;
                } else {
                    sum += x->triple.value * y->triple.value;
                    x = x->right;
                    y = y->down;
                }
            }
            builder.Append(i, j, sum);
        }
    }
    return result;
}

// 依序走訪原矩陣的每一行，即為轉置矩陣的每一列
Matrix Matrix::Transpose() const {
    Matrix result;
    Builder builder(result, Cols(), Rows());
    MatrixNode *h = headnode->right;
    for (int j = 0; j < Cols(); j++, h = h->next)
        for (MatrixNode *x = h->down; x != h; x = x->down)
            builder.Append(j, x->triple.row, x->triple.value);
    return result;
}

// ---------------- 主程式 ----------------

// 從鍵盤讀取矩陣，輸入錯誤時可重新輸入；輸入結束 (EOF) 時回傳 false
static bool Input(Matrix &m, const char *name) {
    while (true) {
        cout << "請輸入矩陣 " << name << "（第一行 rows cols，之後 row col value，空白行結束）\n";
        if (cin >> m) return true;
        if (cin.eof()) return false;

        cin.clear();
        string rest;                      // 丟掉剩下的錯誤資料，直到空白行
        while (getline(cin, rest) && rest.find_first_not_of(" \t\r") != string::npos) {}
        cout << "輸入有誤，請重新輸入整個矩陣\n";
    }
}

static bool Load(Matrix &m, const char *name, const char *filename) {
    if (filename == 0) return Input(m, name);
    ifstream file(filename);
    if (!file || !(file >> m)) {
        cerr << "無法讀取檔案：" << filename << '\n';
        return false;
    }
    return true;
}

static void ShowMenu() {
    cout << "\n========== 選單 ==========\n"
         << " 1. A + B\n"
         << " 2. A - B\n"
         << " 3. A * B\n"
         << " 4. A 的轉置\n"
         << " 5. B 的轉置\n"
         << " 6. 顯示 A 和 B\n"
         << " 7. 重新輸入 A 和 B\n"
         << " 8. 測試複製建構與指定運算\n"
         << " 0. 結束程式\n"
         << "請選擇：";
}

static int Run(int argc, char *argv[]) {
    Matrix a, b;
    if (!Load(a, "A", argc > 2 ? argv[1] : 0)) return EXIT_FAILURE;
    if (!Load(b, "B", argc > 2 ? argv[2] : 0)) return EXIT_FAILURE;

    string line;
    while (true) {
        ShowMenu();
        if (!getline(cin, line)) break;
        if (line.find_first_not_of(" \t\r") == string::npos) continue;

        istringstream in(line);
        int choice;
        string extra;
        if (!(in >> choice) || (in >> extra)) choice = -1;
        if (choice == 0) break;

        bool sameSize = a.Rows() == b.Rows() && a.Cols() == b.Cols();

        switch (choice) {
        case 1:
        case 2:
            if (!sameSize)
                cout << "A 與 B 維度不同，無法加減\n";
            else if (choice == 1)
                cout << "\nA + B =\n" << a + b;
            else
                cout << "\nA - B =\n" << a - b;
            break;
        case 3:
            if (a.Cols() != b.Rows())
                cout << "A 的行數不等於 B 的列數，無法相乘\n";
            else
                cout << "\nA * B =\n" << a * b;
            break;
        case 4:
            cout << "\nTranspose(A) =\n" << a.Transpose();
            break;
        case 5:
            cout << "\nTranspose(B) =\n" << b.Transpose();
            break;
        case 6:
            cout << "\nA =\n" << a << "\nB =\n" << b;
            break;
        case 7:
            if (!Input(a, "A") || !Input(b, "B")) return EXIT_FAILURE;
            break;
        case 8: {
            Matrix copy(a);
            cout << "\n複製建構 copy(A) =\n" << copy;
            copy = b;
            cout << "\n指定運算 copy = B =\n" << copy;
            break;
        }
        default:
            cout << "沒有這個選項，請輸入 0 到 8\n";
        }
    }
    cout << "程式結束\n";
    return EXIT_SUCCESS;
}

int main(int argc, char *argv[]) {
    int status = Run(argc, argv);         // Run 結束時所有矩陣已解構
    Matrix::ReleaseAvailableList();
    return status;
}
```

3.效能分析
-

矩陣為 m 列 n 行,p = max(m, n),t 為非零項數。下標 A、B 代表兩個運算元,乘法中 A 為 m×n、B 為 n×q。

|操作|時間|額外空間|說明|
|---|---|---|---|
|`>>`|O(p+t)|O(p+t)|依序讀入,每項 O(1) 接到尾端(每行字串長度視為常數)|
|`<<`|O(p+t)|O(1)|沿每一列走訪|
|拷貝建構子|O(p+t)|O(p+t)|深層複製|
|`operator=`|O(p+t + p舊)|O(p+t)|複製後回收舊節點|
|解構子|O(p)|O(1)|整列一次接回 `av`|
|`+`、`-`|O(p + tA + tB)|O(p + tA + tB)|逐列合併|
|`*`|O(p + m·q + q·tA + m·tB)|O(p + 結果項數)|每組 (列, 行) 做一次合併|
|`Transpose`|O(p+t)|O(p+t)|沿每一行走訪|

乘法的 p 取結果矩陣的 max(m, q)。

**和二維陣列比較**

|項目|二維陣列|本作業|
|---|---|---|
|儲存空間|O(m·n)|O(p+t)|
|加減法|O(m·n)|O(p + tA + tB)|
|乘法|O(m·n·q)|O(p + m·q + q·tA + m·tB)|
|隨機存取某一格|O(1)|需沿列走訪|

矩陣很稀疏時,鏈結串列較省空間和時間。矩陣很密時,每個節點多出的指標反而是負擔。

4.測試與驗證
-

編譯與執行:

```
g++ -std=c++11 -Wall -Wextra -g -fsanitize=address,undefined -o hw4 sparse_matrix.cpp
./hw4
```

也可以從檔案讀入兩個矩陣:`./hw4 a.txt b.txt`

**測試 1 的輸入**

```
3 3
0 0 1
0 2 2
1 1 3
2 0 4

3 3
0 0 5
1 1 -3
2 0 6
2 2 7

```

**測試 1 的運算結果**(選單依序選 1、2、3、4)

```
A + B =
3 3
0 0 6
0 2 2
2 0 10
2 2 7

A - B =
3 3
0 0 -4
0 2 2
1 1 6
2 0 -2
2 2 -7

A * B =
3 3
0 0 17
0 2 14
1 1 -9
2 0 20

Transpose(A) =
3 3
0 0 1
0 2 4
1 1 3
2 0 2
```

**其他測試**

|#|測試目的|輸入 A / B|結果|
|---|---|---|---|
|1|一般情況|如上|加、減、乘、轉置皆與手算相同|
|2|相加完全抵銷|B = -A(2×2 對角矩陣 1, 2)|A+B 沒有任何非零項;A*B 對角線為 -1、-4|
|3|零矩陣|A 全為 0 / B 只有 (0,1)=5|A+B = B;A*B 全為 0|
|4|非方陣|2×3 / 3×2|A*B 為 2×2:(0,0)=12、(0,1)=4、(1,0)=15;轉置為 3×2|
|5|維度不符|2×3 / 2×2|提示無法加減、無法相乘|
|6|索引超出範圍|2×2 輸入 `2 0 1`|顯示輸入錯誤,可重新輸入|
|7|順序錯誤|先 `1 1 5` 再 `0 0 1`|顯示輸入錯誤,可重新輸入|
|8|大型稀疏矩陣|1000×1000,各 2 個非零項|A+B:(0,999)=6、(999,0)=8;A*B:(0,0)=10、(999,999)=12|
|9|選單輸入錯誤|`abc`、`9`|提示重新選擇|

**記憶體檢查**

用 `-fsanitize=address,undefined` 編譯,跑完以上測資,AddressSanitizer 和 UndefinedBehaviorSanitizer 沒有回報錯誤或記憶體洩漏。

5.申論以及開發報告
-

**為什麼用鏈結串列存稀疏矩陣?**

二維陣列不管有沒有值都要佔空間。鏈結串列只存非零項,而且運算後非零項的數量會改變,用串列可以動態增減,不用事先估計大小。

**為什麼每個節點要有 `down` 和 `right`?**

加減法需要沿列走,乘法和轉置需要沿行走。兩個方向都串起來,就不用為了找某一行而掃過整個矩陣。代價是每個節點多一個指標。

**為什麼要用環狀串列和 available-space list?**

環狀串列走回標頭就知道結束,空列也不用當特例。解構時整條列串列只要改兩個指標就能接回 `av`,所以解構是 O(p),和非零項數無關。之後建立新矩陣可以重複使用這些節點。程式結束前再呼叫 `ReleaseAvailableList` 真正釋放。

**為什麼要自己寫拷貝建構子、`operator=`、解構子?**

預設的複製只會複製 `headnode` 指標,兩個物件會共用節點,解構時同一批節點會被回收兩次。所以要做深層複製。

**實作時需要注意的地方**

1. `Clear` 要先記下 `x->right`,再改指標,否則會找不到該列的元素。
2. `union` 中的 `next` 和 `triple` 不能混用,要分清楚標頭節點和元素節點。
3. `ReleaseAvailableList` 必須在所有矩陣解構之後呼叫,所以主要流程放在 `Run` 裡。
4. 非方陣時標頭節點數是 max(m, n),走訪列只走前 m 個,走訪行只走前 n 個。
5. 輸入失敗時不能改到原本的矩陣,所以先讀進暫存物件,成功才交換。

**已知限制**

1. 值用 `double`,絕對值不超過 1e-12 視為 0,極小的數值會被忽略。
2. 輸入必須依列、行遞增排列。
3. 題目寫的 `operator=` 後面有 `const`,但指定運算要修改自己,所以本程式沒有加。
4. 索引從 0 開始。

**心得**

這份作業的難點在於一個節點同時屬於兩條串列,建立時列和行的指標都要接對。把建立矩陣的工作集中在 `Builder` 之後,加、減、乘、轉置只需要依順序加入結果,程式比較好檢查。用 sanitizer 執行可以快速確認沒有指標錯誤和記憶體洩漏。
