#include <iostream>
#include <string>
using namespace std;

constexpr int BOARD_SIZE = 8;
enum Colour { White, Black };
enum MoveResult {
	OutOfBounds,
    NoPieceAtSource,
    NotYourPiece,
    OwnPieceAtDestination,
    IllegalForPiece,
    Moved,
    Captured,
    KingCaptured
};
enum CommandType { Invalid, NewGame, Move, Exit };
enum GameState { NotStarted, InProgress, Over };

struct Position {
    int row;
    int col;
};

struct Command {
    CommandType type;
    string label;
    Position dest;
};

bool inBounds(const Position p) {
    return (p.row >= 0 && p.row < BOARD_SIZE) && (p.col >= 0 && p.col < BOARD_SIZE);
}

int absolute(int x) {
    return (x < 0) ? -x : x;
}

class ChessBoard;

class ChessPiece {
private:
    Colour colour_;
    string label_;

public:
    ChessPiece(Colour colour, const string label) {
    	colour_ = colour;
    	label_ = label;
    }

    virtual ~ChessPiece() {}

    Colour colour() const {
    	return colour_;
    }

    string label() const {
    	return label_;
    }

    virtual bool isValidMove(Position from, Position to, const ChessBoard& board) const = 0;

    virtual bool isKing() const {
    	return false;
    }

    virtual bool promotesAt(Position) const {
    	return false;
    }
};

class Pawn : public ChessPiece {
public:
    Pawn(Colour colour, const string label) : ChessPiece(colour, label) {}
    bool isValidMove(Position from, Position to, const ChessBoard& board) const override;
    bool promotesAt(Position square) const override;
};

class Rook : public ChessPiece {
public:
    Rook(Colour colour, const string label) : ChessPiece(colour, label) {}
    bool isValidMove(Position from, Position to, const ChessBoard& board) const override;
};

class Horse : public ChessPiece {
public:
    Horse(Colour colour, const string label) : ChessPiece(colour, label) {}
    bool isValidMove(Position from, Position to, const ChessBoard& board) const override;
};

class Bishop : public ChessPiece {
public:
    Bishop(Colour colour, const string label) : ChessPiece(colour, label) {}
    bool isValidMove(Position from, Position to, const ChessBoard& board) const override;
};

class Queen : public ChessPiece {
public:
    Queen(Colour colour, const string label) : ChessPiece(colour, label) {}
    bool isValidMove(Position from, Position to, const ChessBoard& board) const override;
};

class King : public ChessPiece {
public:
    King(Colour colour, const string label) : ChessPiece(colour, label) {}
    bool isValidMove(Position from, Position to, const ChessBoard& board) const override;
    bool isKing() const override {
    	return true;
    }
};

class ChessBoard {
private:
	ChessPiece* board[BOARD_SIZE][BOARD_SIZE] = {};

	void clear() {
        for (int i = 0; i < BOARD_SIZE; ++i)
            for (int j = 0; j < BOARD_SIZE; ++j) {
                delete board[i][j];
                board[i][j] = nullptr;
            }
    }

    void setup() {
        for (int j = 0; j < BOARD_SIZE; ++j) {
            board[1][j] = new Pawn(White, "P" + to_string(j + 1));
            board[6][j] = new Pawn(Black, "P" + to_string(j + 1));
        }

        board[0][0] = new Rook  (White, "R1");  board[7][0] = new Rook  (Black, "R1");
        board[0][1] = new Horse (White, "H1");  board[7][1] = new Horse (Black, "H1");
        board[0][2] = new Bishop(White, "B1");  board[7][2] = new Bishop(Black, "B1");
        board[0][3] = new King  (White, "K");   board[7][3] = new King  (Black, "K");
        board[0][4] = new Queen (White, "Q");   board[7][4] = new Queen (Black, "Q");
        board[0][5] = new Bishop(White, "B2");  board[7][5] = new Bishop(Black, "B2");
        board[0][6] = new Horse (White, "H2");  board[7][6] = new Horse (Black, "H2");
        board[0][7] = new Rook  (White, "R2");  board[7][7] = new Rook  (Black, "R2");
    }

    string freshQueenLabel(Colour colour) const {
        Position unused = {0, 0};
        for (int n = 2; ; ++n) {
            string candidate = "Q" + to_string(n);
            if (!find(colour, candidate, unused))
            	return candidate;
        }
    }

public:
	ChessBoard() {
		setup();
	}

    ~ChessBoard() {
    	clear();
    }

    void reset() {
    	clear();
    	setup();
    }

    const ChessPiece* at(Position p) const {
        if (!inBounds(p))
        	return nullptr;

        return board[p.row][p.col];
    }

    bool find(Colour colour, const string label, Position& out) const {
        for (int i = 0; i < BOARD_SIZE; ++i)
            for (int j = 0; j < BOARD_SIZE; ++j) {
                const ChessPiece* p = board[i][j];

                if (p != nullptr && p->colour() == colour && p->label() == label) {
                    out.row = i;
                    out.col = j;

                    return true;
                }
            }

        return false;
    }

	MoveResult displace(Position from, Position to, Colour mover) {
        if (!inBounds(from) || !inBounds(to))
        	return OutOfBounds;

        ChessPiece* piece = board[from.row][from.col];
        if (piece == nullptr)
        	return NoPieceAtSource;
        if (piece->colour() != mover)
        	return NotYourPiece;

        ChessPiece* target = board[to.row][to.col];
        if (target != nullptr && target->colour() == mover)
        	return OwnPieceAtDestination;

        if (!piece->isValidMove(from, to, *this))
        	return IllegalForPiece;

        MoveResult result = Moved;
        if (target != nullptr) {
            result = target->isKing() ? KingCaptured : Captured;
            delete target;
        }
        board[to.row][to.col]     = piece;
        board[from.row][from.col] = nullptr;

        if (piece->promotesAt(to)) {
            string label = freshQueenLabel(piece->colour());
            board[to.row][to.col] = new Queen(piece->colour(), label);
            delete piece;
        }
        return result;
    }
};

bool isPathClear(Position from, Position to, const ChessBoard& board) {
	if (from.row == to.row) {                                          // moving along a row
        int first = (from.col < to.col) ? from.col : to.col;
        int last  = (from.col < to.col) ? to.col : from.col;

        for (int col = first + 1; col < last; ++col) {
            if (board.at(Position{from.row, col}) != nullptr)
                return false;
        }
        return true;
    }

    if (from.col == to.col) {                                           // moving along a column
        int first = (from.row < to.row) ? from.row : to.row;
        int last  = (from.row < to.row) ? to.row : from.row;

        for (int row = first + 1; row < last; ++row) {
            if (board.at(Position{row, from.col}) != nullptr)
                return false;
        }
        return true;
    }

    if (absolute(to.row - from.row) == absolute(to.col - from.col)) {   // moving diagonally
    	int stepRow  = (to.row > from.row) ? 1 : -1;
    	int stepCol  = (to.col > from.col) ? 1 : -1;
    	int distance = absolute(to.row - from.row);

    	for (int i = 1; i < distance; ++i) {
        	if (board.at(Position{from.row + i*stepRow, from.col + i*stepCol}) != nullptr)
            	return false;
    	}
    	return true;
	}

    return false;
}

bool Pawn::isValidMove(Position from, Position to, const ChessBoard& board) const {
    const int forward  = (board.at(from)->colour() == White) ? 1 : -1;
    const int startRow = (board.at(from)->colour() == White) ? 1 : 6;

    bool sameFile     = (to.col == from.col);
    bool adjacentFile = (to.col == from.col + 1 || to.col == from.col - 1);
    bool oneAhead     = (to.row == from.row + forward);
    bool twoAhead     = (to.row == from.row + 2 * forward);

    // one step forward onto an empty square
    bool step = sameFile && oneAhead && board.at(to) == nullptr;

    // two steps from the start row; the passed-over square AND the destination must be empty
    bool doubleStep = sameFile && twoAhead && from.row == startRow
                      && board.at(Position{from.row + forward, from.col}) == nullptr
                      && board.at(to) == nullptr;

    // one step diagonally onto an enemy piece
    bool capture = adjacentFile && oneAhead
                   && board.at(to) != nullptr
                   && board.at(to)->colour() != board.at(from)->colour();

    return step || doubleStep || capture;
}

bool Pawn::promotesAt(Position to) const {
    if (to.row == 0 || to.row == 7)
        return true;

    return false;
}

bool Rook::isValidMove(Position from, Position to, const ChessBoard& board) const {
    bool sameSquare = (from.row == to.row && from.col == to.col);
    bool straight   = (from.row == to.row || from.col == to.col);

    return straight && !sameSquare && isPathClear(from, to, board);
}

bool Horse::isValidMove(Position from, Position to, const ChessBoard& board) const {
    Position validPos[8] = {
        Position{ from.row + 2, from.col + 1 },
        Position{ from.row + 2, from.col - 1 },
        Position{ from.row - 2, from.col + 1 },
        Position{ from.row - 2, from.col - 1 },
        Position{ from.row + 1, from.col + 2 },
        Position{ from.row - 1, from.col + 2 },
        Position{ from.row + 1, from.col - 2 },
        Position{ from.row - 1, from.col - 2 }
    };

    for (int i = 0; i < 8; ++i) {
        if (to.row == validPos[i].row && to.col == validPos[i].col)
            return true;
    }
    return false;
}

bool Bishop::isValidMove(Position from, Position to, const ChessBoard& board) const {
	bool sameSquare = (from.row == to.row && from.col == to.col);
	bool diagonal   = (absolute(to.row - from.row) == absolute(to.col - from.col));

	return diagonal && !sameSquare && isPathClear(from, to, board);
}

bool Queen::isValidMove(Position from, Position to, const ChessBoard& board) const {
    bool sameSquare = (from.row == to.row && from.col == to.col);
    bool straight   = (from.row == to.row || from.col == to.col);
    bool diagonal   = (absolute(to.row - from.row) == absolute(to.col - from.col));

    return (straight || diagonal) && !sameSquare && isPathClear(from, to, board);
}

bool King::isValidMove(Position from, Position to, const ChessBoard& board) const {
    Position validPos[8] = {
        Position{ from.row, from.col + 1 },
        Position{ from.row, from.col - 1 },
        Position{ from.row + 1, from.col },
        Position{ from.row - 1, from.col },
        Position{ from.row + 1, from.col + 1 },
        Position{ from.row - 1, from.col + 1 },
        Position{ from.row + 1, from.col - 1 },
        Position{ from.row - 1, from.col - 1 }
    };

    for (int i = 0; i < 8; ++i) {
        if (to.row == validPos[i].row && to.col == validPos[i].col)
            return true;
    }
    return false;
}

char upper(char c) {
    return (c >= 'a' && c <= 'z') ? char('A' + c - 'a') : c;
}

string upperCase(string s) {
    string out = s;
    for (int i = 0; i < out.size(); ++i)
        out[i] = upper(out[i]);
    return out;
}

bool parseSquare(string text, Position& out) {
    if (text.size() != 2)
        return false;

    char file = upper(text[0]);
    char rank = text[1];

    if (file < 'A' || file > 'H')
        return false;
    if (rank < '1' || rank > '8')
        return false;

    out.row = rank - '1';
    out.col = 'H' - file;
    return true;
}

int tokenize(string line, string tokens[], int maxTokens) {
    int count = 0;
    int i = 0;
    while (i < line.size() && count < maxTokens) {
        while (i < line.size() && line[i] == ' ')
            ++i;
        if (i == line.size())
            break;
        int start = i;
        while (i < line.size() && line[i] != ' ')
            ++i;
        tokens[count++] = line.substr(start, i - start);
    }
    return count;
}

Command parseCommand(const string line) {
    Command cmd = { Invalid, "", {0, 0} };

    string t[4];
    int n = tokenize(upperCase(line), t, 4);

    if (n == 1 && t[0] == "EXIT") {
        cmd.type = Exit;
    }
    else if (n == 2 && t[0] == "NEW" && t[1] == "GAME") {
        cmd.type = NewGame;
    }
    else if (n == 3 && t[0] == "MOVE" && parseSquare(t[2], cmd.dest)) {
        cmd.type = Move;
        cmd.label = t[1];
    }
    return cmd;
}

void render(const ChessBoard& board) {
    cout << "\n     ";
    for (int j = 0; j < BOARD_SIZE; ++j)
        cout << " " << char('H' - j) << "   ";
    cout << "\n\n";

    for (int i = 0; i < BOARD_SIZE; ++i) {
        cout << "  " << (i + 1) << "  ";
        for (int j = 0; j < BOARD_SIZE; ++j) {
            const ChessPiece* p = board.at(Position{i, j});
            if (p == nullptr) {
                cout << "(  ) ";
            } else {
                string cell = p->label();
                if (cell.size() < 2)
                    cell += ' ';
                if (p->colour() == White)
                    cout << "{" << cell << "} ";
                else
                    cout << "[" << cell << "] ";
            }
        }
        cout << "\n\n";
    }
}

string message(MoveResult r) {
    switch (r) {
        case OutOfBounds:
            return "That square is off the board.";
        case NoPieceAtSource:
            return "There is no piece on that square.";
        case NotYourPiece:
            return "That piece belongs to your opponent.";
        case OwnPieceAtDestination:
            return "You can't capture your own piece.";
        case IllegalForPiece:
            return "That piece can't move like that.";
        case Moved:
        case Captured:
        case KingCaptured:
            return "";
    }
    return "";
}

class Game {
private:
    ChessBoard board;
    Colour current = White;
    GameState state = NotStarted;

    static Colour opponent(Colour c) {
        return c == White ? Black : White;
    }

    static string nameOf(Colour c) {
        return c == White ? "White" : "Black";
    }

public:
    void printPrompt() const {
        if (state == InProgress)
            cout << nameOf(current) << ">> ";
        else
            cout << ">> ";
    }

    void newGame() {
        board.reset();
        current = White;
        state = InProgress;
        render(board);
    }

    void tryMove(const string label, Position dest) {
        if (state == NotStarted) {
            cout << "No game in progress. Type: new game\n";
            return;
        }
        if (state == Over) {
            cout << "The game is over. Type: new game\n";
            return;
        }

        Position from = {0, 0};
        if (!board.find(current, label, from)) {
            cout << nameOf(current) << " has no piece called " << label << ".\n";
            return;
        }

        MoveResult result = board.displace(from, dest, current);
        switch (result) {
            case Moved:
            case Captured:
                render(board);
                current = opponent(current);
                break;
            case KingCaptured:
                render(board);
                cout << "The Winner is " << nameOf(current) << ".\n";
                state = Over;
                break;
            case OutOfBounds:
            case NoPieceAtSource:
            case NotYourPiece:
            case OwnPieceAtDestination:
            case IllegalForPiece:
                cout << message(result) << "\n";
                break;
        }
    }
};

int main() {
    cout << "**************************************************************************************\n"
            "*--------------------------------Welcome-To-Chess.exe--------------------------------*\n"
            "*---------------------------Made-by-Adavya-&-Saanvi-&-Krish--------------------------*\n"
            "**************************************************************************************\n";
    cout << "Type 'new game' to begin, 'exit' to quit.\n\n";

    Game game;
    string line;

    while (true) {
        game.printPrompt();
        if (!getline(cin, line))
            break;

        Command cmd = parseCommand(line);
        switch (cmd.type) {
            case Exit:
                return 0;
            case NewGame:
                game.newGame();
                break;
            case Move:
                game.tryMove(cmd.label, cmd.dest);
                break;
            case Invalid:
                cout << "Invalid command. Try: new game | move <piece> <square> | exit\n";
                break;
        }
        cout << "\n";
    }
    return 0;
}