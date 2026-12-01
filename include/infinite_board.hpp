
#pragma once

#include <algorithm>
#include <memory>
#include <utility>

#include "HashDictionary.hpp"
#include "evaluator.hpp"

class InfiniteBoard {
   private:
    using Coordinate = std::pair<int, int>;
    using CellDictionary = IDictionary<Coordinate, CellState>;

    std::unique_ptr<CellDictionary> cells = std::make_unique<HashDictionary<Coordinate, CellState>>();
    ArraySequence<ArraySequence<Move>> shapes;

    static bool ByPosition(const Move& a, const Move& b) {
        return a.row == b.row ? a.col < b.col : a.row < b.row;
    }

    static void AppendOnce(ArraySequence<Move>& moves, IDictionary<Coordinate, bool>& seen, int row,
                           int col) {
        Coordinate key{row, col};
        if(!seen.ContainsKey(key)) {
            seen.Add(key, true);
            moves.Append({row, col});
        }
    }

    ArraySequence<Move> Anchors(const ArraySequence<Move>& shape) const {
        ArraySequence<Move> anchors;
        HashDictionary<Coordinate, bool> seen;
        cells->ForEach([&](const Coordinate& position, CellState) {
            const auto& [row, col] = position;
            for(const Move& part : shape) { AppendOnce(anchors, seen, row - part.row, col - part.col); }
        });
        return anchors;
    }

   public:
    InfiniteBoard() {
        for(Move step : {Move{0, 1}, Move{1, 0}, Move{1, 1}, Move{1, -1}}) {
            shapes.Append({{0, 0}, step, {2 * step.row, 2 * step.col}});
        }
    }

    InfiniteBoard(const InfiniteBoard& other) : shapes(other.shapes) {
        other.cells->ForEach([&](const Coordinate& position, CellState mark) {
             cells->Add(position, mark);
             });
    }

    InfiniteBoard& operator=(const InfiniteBoard& other) {
        if(this != &other) {
            InfiniteBoard copy(other);
            cells.swap(copy.cells);
            std::swap(shapes, copy.shapes);
        }
        return *this;
    }

    void SetShape(const ArraySequence<Move>& shape) {
        if(shape.empty()) {
            throw std::invalid_argument("Empty shape");
        }
        ArraySequence<ArraySequence<Move>> rotations;
        ArraySequence<Move> rotated = shape;
        for(int turn = 0; turn < 4; ++turn) {
            int top = rotated[0].row;
            int left = rotated[0].col;
            for(const Move& part : rotated) {
                top = std::min(top, part.row);
                left = std::min(left, part.col);
            }
            for(Move& part : rotated) {
                part.row -= top;
                part.col -= left;
            }
            std::sort(rotated.begin(), rotated.end(), ByPosition);

            bool alreadyPresent = std::any_of(rotations.begin(), rotations.end(), [&](const auto& saved) {
                return saved.GetLength() == rotated.GetLength() &&
                       std::equal(saved.begin(), saved.end(), rotated.begin(),
                                  [](Move a, Move b) { return a.row == b.row && a.col == b.col; });
            });
            if(!alreadyPresent) {
                rotations.Append(rotated);
            }
            for(Move& part : rotated) { part = {part.col, -part.row}; }
        }
        shapes = std::move(rotations);
    }
    CellState Get(int row, int col) const {
        Coordinate key{row, col};
        return cells->ContainsKey(key) ? cells->Get(key) : CellState::Empty;
    }

    void Place(int row, int col, CellState mark) {
        if(mark == CellState::Empty || Get(row, col) != CellState::Empty) {
            throw std::invalid_argument("Invalid move");
        }
        cells->Add({row, col}, mark);
    }
    void Erase(int row, int col) {
        Coordinate key{row, col};
        if(cells->ContainsKey(key)) {
            cells->Remove(key);
        }
    }

    void Clear() { cells->Clear(); }

    bool IsFull() const { return false; }

    ArraySequence<Move> GetMoves(int) const {
        ArraySequence<Move> moves;
        if(cells->GetCount() == 0) {
            moves.Append({0, 0});
            return moves;
        }
        HashDictionary<Coordinate, bool> seen;

        cells->ForEach([&](const Coordinate& position, CellState) {
            const auto& [row, col] = position;
            for(int dr = -1; dr <= 1; dr++) {
                for(int dc = -1; dc <= 1; dc++) {
                    if(Get(row + dr, col + dc) == CellState::Empty) {
                        AppendOnce(moves, seen, row + dr, col + dc);
                    }
                }
            }
        });
        std::sort(moves.begin(), moves.end(), ByPosition);
        return moves;
    }
    CellState Winner() const {
        CellState winner = CellState::Empty;
        cells->ForEach([&](const Coordinate& position, CellState mark) {
            if(winner != CellState::Empty) {
                return;
            }
            const auto& [row, col] = position;
            for(const auto& shape : shapes) {
                int top = row - shape[0].row;
                int left = col - shape[0].col;
                bool matches = std::all_of(shape.begin(), shape.end(), [&](Move part) {
                    return Get(top + part.row, left + part.col) == mark;
                });
                if(matches) {
                    winner = mark;
                    return;
                }
            }
        });
        return winner;
    }
    int Score() const {
        long long total = 0;
        for(const auto& shape : shapes) {
            for(auto [row, col] : Anchors(shape)) {
                int crosses = 0, noughts = 0;
                for(Move part : shape) {
                    CellState cell = Get(row + part.row, col + part.col);
                    crosses += cell == CellState::Cross;
                    noughts += cell == CellState::Nought;
                }
                if(!crosses) {
                    total += PowerOfTen(std::min(noughts, 7));
                }
                if(!noughts) {
                    total -= PowerOfTen(std::min(crosses, 7));
                }
            }
        }
        return static_cast<int>(std::clamp(total, 1LL - WIN, 1LL * WIN - 1));
    }
    std::string GetKey(CellState player) const {
        ArraySequence<std::pair<Coordinate, CellState>> pieces;
        cells->ForEach([&](const Coordinate& position, CellState mark) { pieces.Append({position, mark}); });
        if(pieces.GetLength() > 1) {
            std::sort(pieces.begin(), pieces.end());
        }
        std::string result = std::to_string(static_cast<int>(player));
        for(const auto& [position, mark] : pieces) {
            const auto& [row, col] = position;
            result += "/" + std::to_string(row) + "," + std::to_string(col) + ":" +
                      std::to_string(static_cast<int>(mark));
        }
        return result;
    }
};

inline int Evaluate(const InfiniteBoard& board) { return board.Score(); }
