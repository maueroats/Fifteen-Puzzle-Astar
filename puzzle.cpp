#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <curses.h>
#include <map>
#include <queue>
#include <cmath>

using namespace std;

const int SIZE = 4;
const int EMPTY = 0;

typedef vector<int> Board;

// Helper to check if board is solved
bool is_solved(const Board& board) {
    for (int i = 0; i < SIZE * SIZE - 1; ++i) {
        if (board[i] != i + 1) return false;
    }
    return board[SIZE * SIZE - 1] == EMPTY;
}

// Helper to format numbers like the Python version
string pretty(long n) {
    if (n < 1000) return to_string(n);
    if (n < 1000000) return to_string(n / 1000) + "k";
    if (n < 1000000000) {
        // Formats to 1 decimal place for Millions
        char buf[32];
        sprintf(buf, "%.1fM", n / 1000000.0);
        return string(buf);
    }
    char buf[32];
    sprintf(buf, "%.1fG", n / 1000000000.0);
    return string(buf);
}

// Manhattan distance heuristic
int heuristic(const Board& board) {
    int total = 0;
    for (int i = 0; i < SIZE * SIZE; ++i) {
        int val = board[i];
        if (val == EMPTY) continue;
        int target_idx = val - 1;
        int cur_r = i / SIZE, cur_c = i % SIZE;
        int goal_r = target_idx / SIZE, goal_c = target_idx % SIZE;
        total += abs(cur_r - goal_r) + abs(cur_c - goal_c);
    }
    return total;
}

// 15-puzzle solvability check
bool is_solvable(const Board& board) {
    int inversions = 0;
    int empty_row = 0;
    for (int i = 0; i < board.size(); ++i) {
        if (board[i] == EMPTY) {
            empty_row = i / SIZE;
            continue;
        }
        for (int j = i + 1; j < board.size(); ++j) {
            if (board[j] != EMPTY && board[i] > board[j]) inversions++;
        }
    }
    int blank_from_bottom = SIZE - empty_row;
    return (inversions + blank_from_bottom) % 2 == 1;
}

Board shuffle_board() {
    Board board(SIZE * SIZE);
    for (int i = 0; i < SIZE * SIZE - 1; ++i) board[i] = i + 1;
    board[SIZE * SIZE - 1] = EMPTY;

    random_device rd;
    mt19937 g(rd());
    do {
        shuffle(board.begin(), board.end(), g);
    } while (!is_solvable(board) || is_solved(board));
    return board;
}

vector<Board> gen_poss(const Board& board) {
    vector<Board> neighbors;
    int idx = 0;
    while (board[idx] != EMPTY) idx++;
    int r = idx / SIZE, c = idx % SIZE;

    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    for (int i = 0; i < 4; ++i) {
        int nr = r + dr[i], nc = c + dc[i];
        if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE) {
            Board next = board;
            swap(next[idx], next[nr * SIZE + nc]);
            neighbors.push_back(next);
        }
    }
    return neighbors;
}

vector<Board> solve_astar(Board start) {
    typedef pair<int, Board> Node;
    priority_queue<Node, vector<Node>, greater<Node>> pq;
    map<Board, Board> parent;
    map<Board, int> g_score;
    
    // Debugging variables
    long debug_count = 0;
    const long debug_interval = 100000;

    pq.push({heuristic(start), start});
    g_score[start] = 0;

    Board goal(SIZE * SIZE);
    for (int i = 0; i < SIZE * SIZE - 1; ++i) goal[i] = i + 1;
    goal[SIZE * SIZE - 1] = EMPTY;

    while (!pq.empty()) {
        Node curr = pq.top();
        pq.pop();

        int totF = curr.first;
        Board current = curr.second;
        int dist = g_score[current];
        int h = totF - dist;

        // --- UPDATED DEBUG OUTPUT TO SCREEN ---
        debug_count++;
        if (debug_count % debug_interval == 0) {
          // Clear the line first to prevent ghosting of shorter strings
          move(1, 0); 
          clrtoeol(); 
          // Print to the second line (y=1), x=0
          mvprintw(1, 0, "Step %s: |PQ|=%s, f=%d, g=%d, h=%d", 
                   pretty(debug_count / debug_interval).c_str(),
                   pretty(pq.size()).c_str(), 
                   totF, dist, h);
          refresh(); // Required to show the update during the loop
        }

        if (current == goal) {
            fprintf(stderr, "%4ld: |PQ|=%ld, f=%d, g=%d, h=%d ** SUCCESS **\n", 
                    debug_count / debug_interval, pq.size(), totF, dist, h);
            
            vector<Board> path;
            while (current != start) {
                path.push_back(current);
                current = parent[current];
            }
            path.push_back(start);
            reverse(path.begin(), path.end());
            return path;
        }

        for (auto& neighbor : gen_poss(current)) {
            int tent_g = dist + 1;
            if (g_score.find(neighbor) == g_score.end() || tent_g < g_score[neighbor]) {
                g_score[neighbor] = tent_g;
                parent[neighbor] = current;
                pq.push({tent_g + heuristic(neighbor), neighbor});
            }
        }
    }
    return {};
}
void draw(const Board& board) {
    clear();
    int h, w;
    getmaxyx(stdscr, h, w);
    
    // Calculate centering
    int start_y = h / 2 - SIZE;
    int start_x = w / 2 - SIZE * 3;

    // Draw the 4x4 Grid
    for (int i = 0; i < SIZE; ++i) {
        for (int j = 0; j < SIZE; ++j) {
            int val = board[i * SIZE + j];
            if (val != EMPTY) {
                // Use attron/attroff if you want to highlight tiles
                mvprintw(start_y + i * 2, start_x + j * 6, "[%2d]", val);
            } else {
                mvprintw(start_y + i * 2, start_x + j * 6, "    "); // Clear empty slot
            }
        }
    }

    // UI Labels
    mvprintw(start_y + SIZE * 2 + 1, start_x - 5, "Arrows: move | s: shuffle | a: solve | q: quit");
    
    // --- ADDED HEURISTIC DISPLAY ---
    // We use COLOR_PAIR or bold to make it stand out
    attron(A_BOLD);
    mvprintw(start_y + SIZE * 2 + 3, start_x, "Current Heuristic (Manhattan): %d", heuristic(board));
    attroff(A_BOLD);

    if (is_solved(board)) {
        attron(A_REVERSE); // Highlight solved message
        mvprintw(start_y - 2, start_x + 2, " Puzzle Solved! ");
        attroff(A_REVERSE);
    }
    
    refresh();
}

void move_board(Board& board, int key) {
    int idx = 0;
    while (board[idx] != EMPTY) idx++;
    int r = idx / SIZE, c = idx % SIZE;
    int nr = r, nc = c;

    if (key == KEY_UP) nr++; // We move the TILE up, so empty moves down
    else if (key == KEY_DOWN) nr--;
    else if (key == KEY_LEFT) nc++;
    else if (key == KEY_RIGHT) nc--;

    if (nr >= 0 && nr < SIZE && nc >= 0 && nc < SIZE) {
        swap(board[idx], board[nr * SIZE + nc]);
    }
}

int main() {
    initscr();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);

    Board board = shuffle_board();
    bool running = true;
    vector<Board> path;
    int path_idx = 0;

    while (running) {
        draw(board);
        int key = getch();

        if (key == 'q') running = false;
        else if (key == 's') board = shuffle_board();
        else if (key == 'a') {
            mvprintw(0, 0, "Solving... please wait.");
            refresh();
            path = solve_astar(board);
            if (!path.empty()) {
                path_idx = 0;
                while (true) {
                    board = path[path_idx];
                    draw(board);
                    // --- UPDATED CRAWL UI ---
                    attron(A_REVERSE); // Highlight the crawl status
                    mvprintw(0, 0, " CRAWL MODE: Step %d of %ld ", path_idx + 1, path.size());
                    attroff(A_REVERSE);
                    
                    mvprintw(2, 0, " Use Left/Right arrows to scrub | Press 'q' to exit crawl ");
                    int c_key = getch();
                    if (c_key == KEY_RIGHT) path_idx = min((int)path.size() - 1, path_idx + 1);
                    else if (c_key == KEY_LEFT) path_idx = max(0, path_idx - 1);
                    else if (c_key == 'q') break;
                }
            }
        } else {
            move_board(board, key);
        }
    }

    endwin();
    return 0;
}
