#include <algorithm>
#include <cassert>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
#include <limits>
#include <random>

using namespace std;

/// 게임 보드의 열 번호
enum class Column { A, B, C, D, E, F };
/// 게임 보드의 행 번호
enum class Row { _1, _2, _3, _4, _5, _6 };
/// 게임 보드의 부호
enum class Sign { Minus, Plus };
/// 게임 타일의 색
enum class Color { R, G, B, Y };
/// 게임 타일의 문양
enum class Symbol { _1, _2, _3, _4 };

/// 게임 보드의 칸
struct Cell {
    Column col;
    Row row;
    Sign sign;

    Cell(Column col, Row row, Sign sign) : col(col), row(row), sign(sign) {}

    /// 금지 칸 여부 제외
    bool is_valid() const {
        return !((col == Column::A && row == Row::_1 && sign == Sign::Minus) ||
                 (col == Column::A && row == Row::_4 && sign == Sign::Minus) ||
                 (col == Column::C && row == Row::_3 && sign == Sign::Plus) ||
                 (col == Column::C && row == Row::_6 && sign == Sign::Plus) ||
                 (col == Column::D && row == Row::_1 && sign == Sign::Minus) ||
                 (col == Column::D && row == Row::_4 && sign == Sign::Minus) ||
                 (col == Column::F && row == Row::_3 && sign == Sign::Plus) ||
                 (col == Column::F && row == Row::_6 && sign == Sign::Plus));
    }

    /// 인접 여부(게임 규칙)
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

    /// 모든 합법 칸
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

/// 타일
struct Tile {
    Color color;
    Symbol symbol;

    Tile(Color color, Symbol symbol) : color(color), symbol(symbol) {}

    /// 점수 계산시 동일 판단(선공: 문양, 후공: 색)
    bool is_same(const Tile& other, bool first) const {
        if (first) return symbol == other.symbol;
        return color == other.color;
    }

    bool operator==(const Tile& other) const {
        return color == other.color && symbol == other.symbol;
    }
};

/// 게임 상태
class Game {
   private:
    vector<Tile> my_tiles;
    vector<Tile> opp_tiles;
    bool is_first;
    vector<pair<Cell, Tile>> board;

    /// 빈칸의 그래프 차수(2 또는 3). 보드 존재/금지 여부만 고려.
    static int cell_degree(const Cell& c) {
        auto okCol = [](int x) -> bool { return 0 <= x && x < 6; };
        auto okRow = [](int x) -> bool { return 0 <= x && x < 6; };
        auto makeCol = [](int x) -> Column { return static_cast<Column>(x); };
        auto makeRow = [](int x) -> Row { return static_cast<Row>(x); };

        int ci = (int)c.col, ri = (int)c.row;
        int deg = 0;

        if (c.sign == Sign::Minus) {
            // same cell +
            {
                Cell n(c.col, c.row, Sign::Plus);
                if (n.is_valid()) ++deg;
            }
            // left column, same row, +
            if (okCol(ci - 1)) {
                Cell n(makeCol(ci - 1), c.row, Sign::Plus);
                if (n.is_valid()) ++deg;
            }
            // same column, row-1, +
            if (okRow(ri - 1)) {
                Cell n(c.col, makeRow(ri - 1), Sign::Plus);
                if (n.is_valid()) ++deg;
            }
        } else { // Plus
            // same cell -
            {
                Cell n(c.col, c.row, Sign::Minus);
                if (n.is_valid()) ++deg;
            }
            // right column, same row, -
            if (okCol(ci + 1)) {
                Cell n(makeCol(ci + 1), c.row, Sign::Minus);
                if (n.is_valid()) ++deg;
            }
            // same column, row+1, -
            if (okRow(ri + 1)) {
                Cell n(c.col, makeRow(ri + 1), Sign::Minus);
                if (n.is_valid()) ++deg;
            }
        }
        return deg;
    }

   public:
    Game(vector<Tile> my_tiles, vector<Tile> opp_tiles, bool is_first)
        : my_tiles(std::move(my_tiles)), opp_tiles(std::move(opp_tiles)), is_first(is_first) {}

    /// 현재 상태에서 그리디 한 수 고르기
    pair<Cell, Tile> calculate_move(int my_time, int opp_time) {
        (void)my_time; (void)opp_time;

        // 현재 보드 점수(내/상대)
        int my_before  = calculate_score(board,  is_first);
        int opp_before = calculate_score(board, !is_first);

        // 빈칸 목록
        vector<Cell> empty_cells;
        {
            vector<Cell> all = Cell::get_all_cells();
            for (const Cell& c : all) {
                bool used = any_of(board.begin(), board.end(),
                                   [&](const pair<Cell, Tile>& p){ return p.first == c; });
                if (!used) empty_cells.push_back(c);
            }
        }

        // 후보 중 최선(동점: 최대 차수 → 랜덤)
        int best_value = numeric_limits<int>::min();
        int best_degree = -1;
        vector<pair<Cell, Tile>> best_moves;

        for (const Tile& tile : my_tiles) {
            for (const Cell& cell : empty_cells) {
                vector<pair<Cell, Tile>> test_board = board;
                test_board.push_back({cell, tile});

                int my_after  = calculate_score(test_board,  is_first);
                int opp_after = calculate_score(test_board, !is_first);

                int value = (my_after - my_before) - (opp_after - opp_before);
                int deg = cell_degree(cell);

                if (value > best_value) {
                    best_value = value;
                    best_degree = deg;
                    best_moves.clear();
                    best_moves.push_back({cell, tile});
                } else if (value == best_value) {
                    if (deg > best_degree) {
                        best_degree = deg;
                        best_moves.clear();
                        best_moves.push_back({cell, tile});
                    } else if (deg == best_degree) {
                        best_moves.push_back({cell, tile});
                    }
                }
            }
        }

        assert(!best_moves.empty() && "No valid move found");

        // 랜덤 선택 (동점 & 동일 차수 후보들 중에서)
        static random_device rd;
        static mt19937 rng(rd());
        uniform_int_distribution<int> dist(0, (int)best_moves.size() - 1);
        return best_moves[dist(rng)];
    }

    /// 상태 업데이트
    void update_action(bool my_action, pair<Cell, Tile> action,
                       optional<Tile> get, optional<int> used_time) {
        (void)used_time;
        board.push_back(action);

        if (my_action) {
            auto it = find(my_tiles.begin(), my_tiles.end(), action.second);
            assert(it != my_tiles.end());
            my_tiles.erase(it);
            if (get) my_tiles.push_back(*get);
        } else {
            auto it = find(opp_tiles.begin(), opp_tiles.end(), action.second);
            assert(it != opp_tiles.end());
            opp_tiles.erase(it);
            if (get) opp_tiles.push_back(*get);
        }
    }

    /// 보드 점수(선공: 문양, 후공: 색) = 그룹별 s^2 총합
    static int calculate_score(const vector<pair<Cell, Tile>>& board, bool first) {
        if (board.empty()) return 0;

        int n = (int)board.size();
        vector<vector<bool>> adj(n, vector<bool>(n, false));

        // 인접행렬(같은 속성 & 보드 인접)
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < n; j++) {
                if (i == j ||
                    (board[i].first.is_adjacent(board[j].first) &&
                     board[i].second.is_same(board[j].second, first))) {
                    adj[i][j] = true;
                }
            }
        }

        // Warshall (연결 닫힘)
        for (int k = 0; k < n; k++)
            for (int i = 0; i < n; i++)
                if (adj[i][k])
                    for (int j = 0; j < n; j++)
                        if (adj[k][j]) adj[i][j] = true;

        // 각 행의 true 개수 합 = 모든 타일의 “같은 컴포넌트 크기” 합
        int total = 0;
        for (int i = 0; i < n; i++)
            total += (int)count(adj[i].begin(), adj[i].end(), true);
        return total;
    }
};

// ================================ 입출력 및 파싱 Helper ================================
optional<Column> column_from_char(char c) {
    if ('a' <= c && c <= 'f') return Column(c - 'a');
    return nullopt;
}
char column_to_char(Column col) { return 'a' + (int)col; }

optional<Row> row_from_char(char c) {
    if ('1' <= c && c <= '6') return Row(c - '1');
    return nullopt;
}
char row_to_char(Row row) { return '1' + (int)row; }

optional<Sign> sign_from_char(char c) {
    if (c == '-') return Sign::Minus;
    if (c == '+') return Sign::Plus;
    return nullopt;
}
char sign_to_char(Sign sign) { return (sign == Sign::Minus ? '-' : '+'); }

optional<Color> color_from_char(char c) {
    if (c == 'R') return Color::R;
    if (c == 'G') return Color::G;
    if (c == 'B') return Color::B;
    if (c == 'Y') return Color::Y;
    return nullopt;
}
char color_to_char(Color color) {
    switch (color) {
        case Color::R: return 'R';
        case Color::G: return 'G';
        case Color::B: return 'B';
        case Color::Y: return 'Y';
    }
    assert(false); return '?';
}

optional<Symbol> symbol_from_char(char c) {
    if (c == '1') return Symbol::_1;
    if (c == '2') return Symbol::_2;
    if (c == '3') return Symbol::_3;
    if (c == '4') return Symbol::_4;
    return nullopt;
}
char symbol_to_char(Symbol symbol) {
    switch (symbol) {
        case Symbol::_1: return '1';
        case Symbol::_2: return '2';
        case Symbol::_3: return '3';
        case Symbol::_4: return '4';
    }
    assert(false); return '?';
}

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
    return string(1, column_to_char(cell.col)) +
           string(1, row_to_char(cell.row)) +
           string(1, sign_to_char(cell.sign));
}

optional<Tile> parse_tile(const string& s) {
    if (s.length() != 2) return nullopt;
    auto color = color_from_char(s[0]);
    auto symbol = symbol_from_char(s[1]);
    if (!color || !symbol) return nullopt;
    return Tile(color.value(), symbol.value());
}
string tile_to_string(const Tile& tile) {
    return string(1, color_to_char(tile.color)) +
           string(1, symbol_to_char(tile.symbol));
}
// ================================================================================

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
            cout << "OK" << endl;
            cout.flush();
        } else if (command == "INIT") {
            vector<Tile> my_tiles;
            for (int i = 0; i < 5; i++) {
                string tile_str; iss >> tile_str;
                auto tile = parse_tile(tile_str); assert(tile);
                my_tiles.push_back(*tile);
            }
            vector<Tile> opp_tiles;
            for (int i = 0; i < 5; i++) {
                string tile_str; iss >> tile_str;
                auto tile = parse_tile(tile_str); assert(tile);
                opp_tiles.push_back(*tile);
            }
            assert(is_first);
            game = Game(my_tiles, opp_tiles, *is_first);
        } else if (command == "TIME") {
            int my_time, opp_time; iss >> my_time >> opp_time;
            assert(game);
            last_move = game->calculate_move(my_time, opp_time);
            const auto& [cell, tile] = *last_move;
            cout << "PUT " << cell_to_string(cell) << " " << tile_to_string(tile) << endl;
            cout.flush();
        } else if (command == "GET") {
            string get_str; iss >> get_str;
            optional<Tile> get_tile = nullopt;
            if (get_str != "X0") {
                get_tile = parse_tile(get_str); assert(get_tile);
            }
            assert(game && last_move);
            game->update_action(true, *last_move, get_tile, nullopt);
        } else if (command == "OPP") {
            string cell_str, tile_str, get_str; int opp_time;
            iss >> cell_str >> tile_str >> get_str >> opp_time;
            auto cell = parse_cell(cell_str);
            auto tile = parse_tile(tile_str);
            assert(cell && tile);
            optional<Tile> get_tile = nullopt;
            if (get_str != "X0") {
                get_tile = parse_tile(get_str); assert(get_tile);
            }
            assert(game);
            game->update_action(false, {*cell, *tile}, get_tile, opp_time);
        } else if (command == "FINISH") {
            break;
        } else {
            cerr << "Invalid command: " << command << endl;
            return 1;
        }
    }
    return 0;
}
