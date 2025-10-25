#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

// ========================= 원본 enum/타입 =========================
enum class Column { A, B, C, D, E, F };
enum class Row { _1, _2, _3, _4, _5, _6 };
enum class Sign { Minus, Plus };
enum class Color { R, G, B, Y };
enum class Symbol { _1, _2, _3, _4 };

struct Cell {
    Column col;
    Row row;
    Sign sign;
    Cell(Column col, Row row, Sign sign) : col(col), row(row), sign(sign) {}
    bool is_valid() const {
        return !((col == Column::A && row == Row::_1 && sign == Sign::Minus) ||
                 (col == Column::A && row == Row::_4 && sign == Sign::Minus) ||
                 (col == Column::C && row == Row::_3 && sign == Sign::Plus)  ||
                 (col == Column::C && row == Row::_6 && sign == Sign::Plus)  ||
                 (col == Column::D && row == Row::_1 && sign == Sign::Minus) ||
                 (col == Column::D && row == Row::_4 && sign == Sign::Minus) ||
                 (col == Column::F && row == Row::_3 && sign == Sign::Plus)  ||
                 (col == Column::F && row == Row::_6 && sign == Sign::Plus));
    }
    // 참고용(현재 로직에서는 사전 계산한 인접 리스트 사용)
    bool is_adjacent(const Cell& other) const {
        int dr = (int)other.row - (int)row;
        int dc = (int)other.col - (int)col;
        if (sign == Sign::Minus && other.sign == Sign::Plus) {
            return (dr == 0 && dc == 0) || (dr == 0 && dc == -1) || (dr == -1 && dc == 0);
        } else if (sign == Sign::Plus && other.sign == Sign::Minus) {
            return (dr == 0 && dc == 0) || (dr == 0 && dc == 1) || (dr == 1 && dc == 0);
        }
        return false;
    }
    static vector<Cell> get_all_cells() {
        vector<Cell> cells;
        const Column columns[] = {Column::A, Column::B, Column::C, Column::D, Column::E, Column::F};
        const Row rows[] = {Row::_1, Row::_2, Row::_3, Row::_4, Row::_5, Row::_6};
        const Sign signs[] = {Sign::Minus, Sign::Plus};
        for (Column col : columns) {
            for (Row row : rows) {
                for (Sign sign : signs) {
                    Cell cell(col, row, sign);
                    if (cell.is_valid()) cells.push_back(cell);
                }
            }
        }
        return cells;
    }
    bool operator==(const Cell& other) const {
        return col == other.col && row == other.row && sign == other.sign;
    }
};

struct Tile {
    Color color;
    Symbol symbol;
    Tile(Color color, Symbol symbol) : color(color), symbol(symbol) {}
    bool is_same(const Tile& other, bool first) const {
        if (first) return symbol == other.symbol;
        return color == other.color;
    }
    bool operator==(const Tile& other) const {
        return color == other.color && symbol == other.symbol;
    }
};

// ========================= IO Helper =========================
optional<Column> column_from_char(char c) { if ('a' <= c && c <= 'f') return Column(c - 'a'); return nullopt; }
char column_to_char(Column col) { return 'a' + (int)col; }
optional<Row> row_from_char(char c) { if ('1' <= c && c <= '6') return Row(c - '1'); return nullopt; }
char row_to_char(Row row) { return '1' + (int)row; }
optional<Sign> sign_from_char(char c) { if (c=='-') return Sign::Minus; if (c=='+') return Sign::Plus; return nullopt; }
char sign_to_char(Sign sign) { return sign==Sign::Minus?'-':'+'; }
optional<Color> color_from_char(char c) { if (c=='R') return Color::R; if (c=='G') return Color::G; if (c=='B') return Color::B; if (c=='Y') return Color::Y; return nullopt; }
char color_to_char(Color color) { switch (color){case Color::R: return 'R'; case Color::G: return 'G'; case Color::B: return 'B'; case Color::Y: return 'Y';} return '?'; }
optional<Symbol> symbol_from_char(char c) { if (c=='1') return Symbol::_1; if (c=='2') return Symbol::_2; if (c=='3') return Symbol::_3; if (c=='4') return Symbol::_4; return nullopt; }
char symbol_to_char(Symbol symbol) { switch (symbol){case Symbol::_1: return '1'; case Symbol::_2: return '2'; case Symbol::_3: return '3'; case Symbol::_4: return '4';} return '?'; }

optional<Cell> parse_cell(const string& s) {
    if (s.length() != 3) return nullopt;
    auto col = column_from_char(s[0]);
    auto row = row_from_char(s[1]);
    auto sign = sign_from_char(s[2]);
    if (!col || !row || !sign) return nullopt;
    Cell cell(col.value(), row.value(), sign.value());
    if (cell.is_valid()) return cell;
    return nullopt;
}
string cell_to_string(const Cell& cell) {
    return string(1, column_to_char(cell.col)) + string(1, row_to_char(cell.row)) + string(1, sign_to_char(cell.sign));
}
optional<Tile> parse_tile(const string& s) {
    if (s.length() != 2) return nullopt;
    auto color = color_from_char(s[0]);
    auto symbol = symbol_from_char(s[1]);
    if (!color || !symbol) return nullopt;
    return Tile(color.value(), symbol.value());
}
string tile_to_string(const Tile& tile) {
    return string(1, color_to_char(tile.color)) + string(1, symbol_to_char(tile.symbol));
}

// ========================= DSU =========================
struct DSU {
    vector<int> parent, sz; // parent==-1 이면 비활성(해당 속성의 타일이 없음)
    DSU() {}
    DSU(int n) { init(n); }
    void init(int n) { parent.assign(n, -1); sz.assign(n, 0); }
    bool active(int v) const { return parent[v] != -1; }
    void activate(int v) { parent[v] = v; sz[v] = 1; }
    int find(int v) {
        while (parent[v] != v) { parent[v] = parent[parent[v]]; v = parent[v]; }
        return v;
    }
    int size_of_root_by_id(int r) const { return sz[r]; }
    int size_of(int v) { return sz[find(v)]; }
    bool unite(int a, int b) {
        a = find(a); b = find(b);
        if (a == b) return false;
        if (sz[a] < sz[b]) swap(a, b);
        parent[b] = a;
        sz[a] += sz[b];
        return true;
    }
};

// ========================= 게임 로직 =========================
class Game {
private:
    // 기본 상태
    vector<Tile> my_tiles, opp_tiles;
    bool is_first;
    bool bag_empty = false;

    // 보드 인덱싱
    int N; // 유효 칸 수(64)
    vector<Cell> id_to_cell;
    int idxOf[6][6][2]; // 존재하지 않으면 -1
    vector<vector<int>> neighbors; // 각 칸의 인접 칸 id 리스트(규칙대로 최대 3개)
    vector<optional<Tile>> board; // 길이 N

    // DSU 8개
    DSU colorDSU[4];
    DSU symbolDSU[4];

    // 현재 보드 점수 합 (전체 보드 기준)
    long long symbolScore = 0; // 모든 문양 컴포넌트의 |C|^2 합
    long long colorScore  = 0; // 모든 색   컴포넌트의 |C|^2 합

    // RNG (동률 무작위 선택용)
    mt19937 rng;

    // 편의 변환
    static int colI(Column c){ return (int)c; }
    static int rowI(Row r){ return (int)r; }
    static int signI(Sign s){ return s==Sign::Minus?0:1; }
    static int colorI(Color c){ return (int)c; }
    static int symbolI(Symbol s){ return (int)s; }

    // 보드 구축
    void build_index_and_neighbors() {
        for (int a=0;a<6;a++) for (int b=0;b<6;b++) for (int c=0;c<2;c++) idxOf[a][b][c] = -1;
        id_to_cell = Cell::get_all_cells();
        N = (int)id_to_cell.size(); // 64
        for (int i=0;i<N;i++) {
            const Cell& cell = id_to_cell[i];
            idxOf[colI(cell.col)][rowI(cell.row)][signI(cell.sign)] = i;
        }
        neighbors.assign(N, {});
        for (int i=0;i<N;i++) {
            const Cell& cell = id_to_cell[i];
            int a = colI(cell.col), b = rowI(cell.row), s = signI(cell.sign);
            auto add_nb = [&](int aa,int bb,int ss){
                if (0<=aa && aa<6 && 0<=bb && bb<6 && (ss==0 || ss==1)) {
                    int id = idxOf[aa][bb][ss];
                    if (id != -1) neighbors[i].push_back(id);
                }
            };
            if (s==0) { // Minus -> Plus: same, left, down
                add_nb(a, b, 1);
                add_nb(a-1, b, 1);
                add_nb(a, b-1, 1);
            } else {    // Plus -> Minus: same, right, up
                add_nb(a, b, 0);
                add_nb(a+1, b, 0);
                add_nb(a, b+1, 0);
            }
        }
    }

    // 빈칸 차수(현재 비어있는 이웃 수)
    int empty_degree(int idx) const {
        int c = 0;
        for (int nb : neighbors[idx]) if (!board[nb].has_value()) ++c;
        return c;
    }

    // 한 수의 색/문양 점수 증가량 계산 (이웃 최대 3개이므로 O(1))
    pair<long long,long long> delta_for_move(int idx, const Tile& t) {
        long long dSym = 0, dCol = 0;

        // 문양
        {
            int s = symbolI(t.symbol);
            long long sum = 0, sumSq = 0;
            int roots[3], rCnt = 0;

            for (int nb : neighbors[idx]) {
                if (board[nb].has_value() && board[nb]->symbol == t.symbol) {
                    int r = symbolDSU[s].find(nb);
                    bool seen=false;
                    for (int k=0;k<rCnt;k++) if (roots[k]==r) { seen=true; break; }
                    if (!seen) {
                        roots[rCnt++] = r;
                        int sz = symbolDSU[s].size_of_root_by_id(r);
                        sum   += sz;
                        sumSq += 1LL*sz*sz;
                    }
                }
            }
            long long S = 1 + sum;
            dSym = S*S - sumSq;
        }
        // 색
        {
            int c = colorI(t.color);
            long long sum = 0, sumSq = 0;
            int roots[3], rCnt = 0;

            for (int nb : neighbors[idx]) {
                if (board[nb].has_value() && board[nb]->color == t.color) {
                    int r = colorDSU[c].find(nb);
                    bool seen=false;
                    for (int k=0;k<rCnt;k++) if (roots[k]==r) { seen=true; break; }
                    if (!seen) {
                        roots[rCnt++] = r;
                        int sz = colorDSU[c].size_of_root_by_id(r);
                        sum   += sz;
                        sumSq += 1LL*sz*sz;
                    }
                }
            }
            long long S = 1 + sum;
            dCol = S*S - sumSq;
        }
        return {dSym, dCol};
    }

    // 실제로 한 수 적용(점수 누적 + DSU 활성/합치기 + 보드 갱신)
    void apply_move_internal(int idx, const Tile& t, long long& out_dSym, long long& out_dCol) {
        auto [dSym, dCol] = delta_for_move(idx, t);
        symbolScore += dSym;
        colorScore  += dCol;
        out_dSym = dSym; out_dCol = dCol;

        // 보드에 배치
        board[idx] = t;

        // DSU 활성/유니온 (문양)
        {
            int s = symbolI(t.symbol);
            if (!symbolDSU[s].active(idx)) symbolDSU[s].activate(idx);
            for (int nb : neighbors[idx]) {
                if (board[nb].has_value() && board[nb]->symbol == t.symbol)
                    symbolDSU[s].unite(idx, nb);
            }
        }
        // DSU 활성/유니온 (색)
        {
            int c = colorI(t.color);
            if (!colorDSU[c].active(idx)) colorDSU[c].activate(idx);
            for (int nb : neighbors[idx]) {
                if (board[nb].has_value() && board[nb]->color == t.color)
                    colorDSU[c].unite(idx, nb);
            }
        }
    }

    // 벡터에서 타일 하나(첫 번째로 일치하는 것) 제거
    static void erase_one(vector<Tile>& v, const Tile& t) {
        auto it = find(v.begin(), v.end(), t);
        assert(it != v.end());
        v.erase(it);
    }

    // 시뮬레이션용 스냅샷 구조체
    struct Snapshot {
        vector<optional<Tile>> board;
        DSU colorDSU[4];
        DSU symbolDSU[4];
        long long symbolScore, colorScore;
        vector<Tile> my_tiles, opp_tiles;
    };
    Snapshot save_snapshot() const {
        Snapshot s;
        s.board = board;
        for (int i=0;i<4;i++) { s.colorDSU[i] = colorDSU[i]; s.symbolDSU[i] = symbolDSU[i]; }
        s.symbolScore = symbolScore; s.colorScore = colorScore;
        s.my_tiles = my_tiles; s.opp_tiles = opp_tiles;
        return s;
    }
    void load_snapshot(const Snapshot& s) {
        board = s.board;
        for (int i=0;i<4;i++) { colorDSU[i] = s.colorDSU[i]; symbolDSU[i] = s.symbolDSU[i]; }
        symbolScore = s.symbolScore; colorScore = s.colorScore;
        my_tiles = s.my_tiles; opp_tiles = s.opp_tiles;
    }

    // 공통 그리디 선택(tiles: 후보 손패, firstPerspective: 이 플레이어가 선공 관점인지)
    pair<int, Tile> choose_greedy_move(vector<Tile>& tiles, bool firstPerspective) {
        struct Cand { int idx; Tile tile; long long dd; int deg; };
        long long best = (long long)-9e18;
        int bestDeg = -1;
        vector<Cand> bag;

        for (const Tile& t : tiles) {
            for (int idx=0; idx<N; ++idx) if (!board[idx].has_value()) {
                auto [dSym, dCol] = delta_for_move(idx, t);
                long long diff = firstPerspective ? (dSym - dCol) : (dCol - dSym);
                int deg = empty_degree(idx);

                if (diff > best) { best = diff; bestDeg = deg; bag.clear(); bag.push_back({idx, t, diff, deg}); }
                else if (diff == best) {
                    if (deg > bestDeg) { bestDeg = deg; bag.clear(); bag.push_back({idx, t, diff, deg}); }
                    else if (deg == bestDeg) bag.push_back({idx, t, diff, deg});
                }
            }
        }
        assert(!bag.empty());
        uniform_int_distribution<int> dist(0, (int)bag.size()-1);
        auto pick = bag[dist(rng)];
        return {pick.idx, pick.tile};
    }

    // 엔드게임: 첫 수 전수 + 이후 양측 그리디 시뮬레이션
    pair<int, Tile> choose_endgame_move() {
        struct First { int idx; Tile tile; long long finalDiff; int deg; };
        vector<First> cands;

        // 현재 모든 가능한 첫 수 생성
        for (const Tile& t : my_tiles) {
            for (int idx=0; idx<N; ++idx) if (!board[idx].has_value()) {
                // 시뮬레이션
                Snapshot snap = save_snapshot();

                // 내 첫 수 적용
                long long dS=0,dC=0;
                apply_move_internal(idx, t, dS, dC);
                vector<Tile> my2 = my_tiles, opp2 = opp_tiles;
                erase_one(my2, t);

                bool turn_is_me = false; // 다음은 상대
                // 이후 끝까지: 매번 그리디
                while (!my2.empty() || !opp2.empty()) {
                    if (turn_is_me) {
                        auto [i2, t2] = choose_greedy_move(my2, is_first);
                        long long _1=0,_2=0; apply_move_internal(i2, t2, _1, _2);
                        erase_one(my2, t2);
                    } else {
                        auto [i2, t2] = choose_greedy_move(opp2, !is_first);
                        long long _1=0,_2=0; apply_move_internal(i2, t2, _1, _2);
                        erase_one(opp2, t2);
                    }
                    turn_is_me = !turn_is_me;
                }
                long long finalDiff = is_first ? (symbolScore - colorScore) : (colorScore - symbolScore);

                // 원상복구
                load_snapshot(snap);

                cands.push_back({idx, t, finalDiff, empty_degree(idx)});
            }
        }

        // 최종 점수차 최대, 동률이면 빈칸 차수 최대, 그래도 동률이면 랜덤
        long long best = (long long)-9e18; int bestDeg = -1;
        vector<int> idxs;
        for (int i=0;i<(int)cands.size();++i) {
            auto &c = cands[i];
            if (c.finalDiff > best) { best = c.finalDiff; bestDeg = c.deg; idxs.clear(); idxs.push_back(i); }
            else if (c.finalDiff == best) {
                if (c.deg > bestDeg) { bestDeg = c.deg; idxs.clear(); idxs.push_back(i); }
                else if (c.deg == bestDeg) idxs.push_back(i);
            }
        }
        assert(!idxs.empty());
        uniform_int_distribution<int> dist(0, (int)idxs.size()-1);
        return { cands[idxs[dist(rng)]].idx, cands[idxs[dist(rng)]].tile };
    }

public:
    Game(vector<Tile> my_tiles, vector<Tile> opp_tiles, bool is_first)
        : my_tiles(my_tiles), opp_tiles(opp_tiles), is_first(is_first) {
        build_index_and_neighbors();
        board.assign(N, nullopt);
        for (int i=0;i<4;i++) { colorDSU[i].init(N); symbolDSU[i].init(N); }
        // RNG 시드(충분히 무작위, 재현 필요시 고정값으로 바꾸세요)
        uint64_t seed = (uint64_t)chrono::steady_clock::now().time_since_epoch().count();
        rng.seed((uint32_t)(seed ^ 0x9e3779b97f4a7c15ULL));
    }

    // 외부에서 필요: 칸<->id
    int cell_to_index(const Cell& c) const { return idxOf[colI(c.col)][rowI(c.row)][signI(c.sign)]; }
    const Cell& index_to_cell(int idx) const { return id_to_cell[idx]; }

    // ======= 필수 구현: 다음 수 계산 =======
    pair<Cell, Tile> calculate_move(int my_time_ms, int /*opp_time_ms*/) {
        // 엔드게임 판단: 주머니 없음 + 양측 5장 이하
        bool endgame = bag_empty && ((int)my_tiles.size() <= 5) && ((int)opp_tiles.size() <= 5);

        int bestIdx; Tile bestTile(Color::R, Symbol::_1);
        if (endgame) {
            tie(bestIdx, bestTile) = choose_endgame_move();
        } else {
            // 안전장치: 시간이 매우 적으면(예: 200ms 이하) 바로 그리디 (엔드게임이어도)
            if (my_time_ms <= 200 && !my_tiles.empty()) {
                tie(bestIdx, bestTile) = choose_greedy_move(my_tiles, is_first);
            } else {
                tie(bestIdx, bestTile) = choose_greedy_move(my_tiles, is_first);
            }
        }
        return { index_to_cell(bestIdx), bestTile };
    }

    // ======= 상태 업데이트 =======
    void update_action(bool my_action, pair<Cell, Tile> action, optional<Tile> get, optional<int> /*used_time*/) {
        int idx = cell_to_index(action.first);
        long long dS=0, dC=0;
        apply_move_internal(idx, action.second, dS, dC);

        if (my_action) {
            erase_one(my_tiles, action.second);
            if (get) my_tiles.push_back(*get);
        } else {
            erase_one(opp_tiles, action.second);
            if (get) opp_tiles.push_back(*get);
        }
    }

    // 주머니 비었는지 반영
    void mark_bag_state_from_get(const string& get_str) {
        if (get_str == "X0") bag_empty = true;
    }
};

// ========================= 메인 I/O 루프 =========================
int main() {
    optional<Game> game = nullopt;
    optional<bool> is_first = nullopt;
    optional<pair<Cell, Tile>> last_move = nullopt;

    string line;
    while (getline(cin, line)) {
        if (line.empty()) continue;
        istringstream iss(line);
        string command; iss >> command;

        if (command == "READY") {
            string first_str; iss >> first_str;
            is_first = (first_str == "FIRST");
            cout << "OK" << endl; cout.flush();
        }
        else if (command == "INIT") {
            vector<Tile> my_tiles;
            for (int i=0;i<5;i++) { string ts; iss >> ts; auto t = parse_tile(ts); assert(t); my_tiles.push_back(*t); }
            vector<Tile> opp_tiles;
            for (int i=0;i<5;i++) { string ts; iss >> ts; auto t = parse_tile(ts); assert(t); opp_tiles.push_back(*t); }
            assert(is_first.has_value());
            game = Game(my_tiles, opp_tiles, *is_first);
        }
        else if (command == "TIME") {
            int my_time, opp_time; iss >> my_time >> opp_time;
            assert(game.has_value());
            last_move = game->calculate_move(my_time, opp_time);
            const auto& [cell, tile] = *last_move;
            cout << "PUT " << cell_to_string(cell) << " " << tile_to_string(tile) << endl;
            cout.flush();
        }
        else if (command == "GET") {
            string get_str; iss >> get_str;
            optional<Tile> get_tile = nullopt;
            if (get_str != "X0") { get_tile = parse_tile(get_str); assert(get_tile); }
            assert(game && last_move);
            game->update_action(true, *last_move, get_tile, nullopt);
            game->mark_bag_state_from_get(get_str);
        }
        else if (command == "OPP") {
            string cell_str, tile_str, get_str; int opp_time;
            iss >> cell_str >> tile_str >> get_str >> opp_time;
            auto cell = parse_cell(cell_str); auto tile = parse_tile(tile_str);
            assert(cell && tile);
            optional<Tile> get_tile = nullopt;
            if (get_str != "X0") { get_tile = parse_tile(get_str); assert(get_tile); }
            assert(game);
            game->update_action(false, {*cell, *tile}, get_tile, opp_time);
            game->mark_bag_state_from_get(get_str);
        }
        else if (command == "FINISH") {
            break;
        }
        else {
            cerr << "Invalid command: " << command << endl;
            return 1;
        }
    }
    return 0;
}
