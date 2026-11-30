#pragma once

#include <cstdint>

#include "HashDictionary.hpp"
#include "evaluator.hpp"

class InfiniteBoard {
   private:
    HashDictionary<unsigned long long, CellState> cells;
    ArraySequence<ArraySequence<Move>> shapes;

    static unsigned long long Key(int row, int col) {
        return (static_cast<unsigned long long>(static_cast<uint32_t>(row)) << 32) |
               static_cast<uint32_t>(col);
    }

    template <typename Function>
    void ForEachPiece(Function visit) const {
        cells.ForEach([&](unsigned long long key, CellState mark) {
            visit(static_cast<int32_t>(key >> 32), static_cast<int32_t>(key), mark);
        });
    }

    static void AppendOnce(ArraySequence<Move>& moves, HashDictionary<unsigned long long, bool>& seen,
                           int row, int col) {
        auto key = Key(row, col);
        if(!seen.ContainsKey(key)) {
            seen.Add(key, true);
            moves.Append({row, col});
        }
    }

    ArraySequence<Move> Anchors(const ArraySequence<Move>& shape) const {
        ArraySequence<Move> anchors;
        HashDictionary<unsigned long long, bool> seen;
        ForEachPiece([&](int row, int col, CellState) {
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

    void SetShape(const ArraySequence<Move>& shape) {
        if(shape.empty()) {
            throw std::invalid_argument("Empty shape");
        }
        shapes = {shape};
    }

    CellState Get(int row, int col) const {
        auto key = Key(row, col);
        return cells.ContainsKey(key) ? cells.Get(key) : CellState::Empty;
    }

    void Place(int row, int col, CellState mark) {
        if(mark == CellState::Empty || Get(row, col) != CellState::Empty) {
            throw std::invalid_argument("Invalid move");
        }
        cells.Add(Key(row, col), mark);
    }

    void Erase(int row, int col) {
        auto key = Key(row, col);
        if(cells.ContainsKey(key)) {
            cells.Remove(key);
        }
    }

    void Clear() { cells.Clear(); }
    bool IsFull() const { return false; }

    ArraySequence<Move> GetMoves(int) const {
        ArraySequence<Move> moves;
        if(cells.GetCount() == 0) {
            moves.Append({0, 0});
            return moves;
        }
        HashDictionary<unsigned long long, bool> seen;
        ForEachPiece([&](int row, int col, CellState) {
            for(int dr = -1; dr <= 1; dr++) {
                for(int dc = -1; dc <= 1; dc++) {
                    if(Get(row + dr, col + dc) == CellState::Empty) {
                        AppendOnce(moves, seen, row + dr, col + dc);
                    }
                }
            }
        });
        std::sort(moves.begin(), moves.end(),
                  [](Move a, Move b) { return a.row == b.row ? a.col < b.col : a.row < b.row; });
        return moves;
    }

    CellState Winner() const {
        CellState winner = CellState::Empty;
        ForEachPiece([&](int row, int col, CellState mark) {
            if(winner != CellState::Empty) {
                return;
            }
            for(const auto& shape : shapes) {
                bool matches = std::all_of(shape.begin(), shape.end(), [&](Move part) {
                    return Get(row + part.row - shape[0].row, col + part.col - shape[0].col) == mark;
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
        ArraySequence<std::pair<unsigned long long, CellState>> pieces;
        cells.ForEach([&](auto key, CellState mark) { pieces.Append({key, mark}); });
        if(pieces.GetLength() > 1) {
            std::sort(pieces.begin(), pieces.end());
        }
        std::string result = std::to_string(static_cast<int>(player));
        for(auto [key, mark] : pieces) {
            result += "/" + std::to_string(key) + ":" + std::to_string(static_cast<int>(mark));
        }
        return result;
    }
};

inline int Evaluate(const InfiniteBoard& board) { return board.Score(); }
