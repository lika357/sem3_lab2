#include "array_sequence.hpp"
#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include "../include/benchmark.hpp"
#include "../include/board.hpp"
#include "../include/infinite_board.hpp"
#include "../include/position_generator.hpp"
#include "../include/search.hpp"
#include "button.hpp"
#include "config.hpp"
#include "horizontal_layout.hpp"
#include "label.hpp"
#include "vertical_layout.hpp"

enum class Screen { MENU, PLAY, ANALYSIS, BENCH };

const int RADIUS_ALL = 99;
const int DICT_BENCH_COUNT = 2000;
const float BOARD_X = 50.0f;
const float BOARD_Y = 200.0f;
const float BOARD_AREA = 440.0f;
const float WINDOW_SCALE = 0.75f;

class TttWindow {
   private:
    sf::RenderWindow window;
    sf::Font font;
    Label titleLabel{"TIC TAC TOE"};

    VerticalLayout menuLayout{LayoutPositions::CHOOSE_X, LayoutPositions::CHOOSE_Y,
                              LayoutPositions::CHOOSE_GAP};
    Button btnPlay{"PLAY VS COMPUTER", ButtonSizes::CHOOSE_W, ButtonSizes::CHOOSE_H};
    Button btnAnalysis{"ANALYSIS", ButtonSizes::CHOOSE_W, ButtonSizes::CHOOSE_H};
    Button btnBench{"BENCHMARK", ButtonSizes::CHOOSE_W, ButtonSizes::CHOOSE_H};

    HorizontalLayout settingsLayout{LayoutPositions::WORK_X, LayoutPositions::FUNC_Y,
                                    LayoutPositions::FUNC_GAP};
    Button btnSize{"", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnLine{"", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnDepth{"", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnRadius{"", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnAlgorithm{"", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnTable{"", ButtonSizes::STACK_W, ButtonSizes::STACK_H};

    HorizontalLayout actionLayout{LayoutPositions::WORK_X, LayoutPositions::FUNC_Y + 60.0f,
                                  LayoutPositions::FUNC_GAP};
    Button btnNew{"NEW GAME", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnRecommend{"RECOMMEND", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnRandom{"RANDOM", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnClear{"CLEAR", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnRun{"RUN", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnSave{"SAVE CSV", ButtonSizes::STACK_W, ButtonSizes::STACK_H};
    Button btnBack{"BACK", ButtonSizes::STACK_W, ButtonSizes::STACK_H};

    Label statusLabel{""};
    Label infoLabel{""};
    Label hintLabel{""};

    ArraySequence<std::unique_ptr<Button>> cells;
    ArraySequence<std::unique_ptr<Label>> searchLabels;
    ArraySequence<std::unique_ptr<Label>> dictLabels;
    ArraySequence<BenchRow> searchRows;
    ArraySequence<DictBenchRow> dictRows;

    Screen screen = Screen::MENU;
    Screen pendingScreen = Screen::MENU;
    bool hasPendingScreen = false;

    int size = 3;
    int line = 3;
    int depth = 9;
    int radius = 1;
    Algorithm algorithm = Algorithm::ALPHABETA;
    TableType tableType = TableType::HASH;

    InfiniteBoard board;
    int top = -3;
    int left = -3;
    float rowRemainder = 0;
    float colRemainder = 0;
    int viewSize = 7;
    int playDepth = 2;
    bool editing = false;
    ArraySequence<bool> draft;
    int GridSize() const { return editing ? 5 : viewSize; }
    bool gameOver = false;
    bool hasRecommendation = false;
    Move recommended = {0, 0};

    static int DefaultDepth(int boardSize) {
        if(boardSize == 3) {
            return 9;
        }
        if(boardSize == 4) {
            return 5;
        }
        if(boardSize == 5) {
            return 4;
        }
        return 3;
    }

    static std::string FormatResult(const SearchResult& result, size_t tableSize) {
        std::stringstream ss;
        ss << "score=" << result.score << "  nodes=" << result.nodes << "  hits=" << result.hits
           << "  table=" << tableSize << "  time=" << std::fixed << std::setprecision(2) << result.ms
           << " ms";
        return ss.str();
    }

    void UpdateSettingsTexts() {
        btnNew.setText(editing ? "CLEAR SHAPE" : "NEW GAME");
        btnClear.setText(editing ? "CLEAR SHAPE" : "CLEAR");
        btnSize.setText("SIZE N: " + std::to_string(size));
        btnLine.setText("LINE K: " + std::to_string(line));
        btnDepth.setText("DEPTH: " + std::to_string(depth));
        btnRadius.setText("RADIUS: " + (radius == RADIUS_ALL ? std::string("ALL") : std::to_string(radius)));
        if(screen != Screen::BENCH) {
            btnSize.setText("VIEW: " + std::to_string(viewSize));
            btnLine.setText(editing ? "APPLY SHAPE" : "DRAW SHAPE");
            btnRadius.setText("NEIGHBOURS: 8");
            btnDepth.setText("DEPTH: " + std::to_string(playDepth));
        }
        btnAlgorithm.setText(AlgorithmName(algorithm));
        btnTable.setText("TABLE: " + TableName(tableType));
    }

    int GetRadius() const { return radius == RADIUS_ALL ? size : radius; }

    void ApplySizeChange() {
        UpdateSettingsTexts();
        if(screen == Screen::BENCH) {
            ClearBench();
            statusLabel.setText("Settings changed, press RUN");
        } else {
            ResetBoard();
        }
    }

    void OnSizeClick() {
        if(screen != Screen::BENCH) {
            if(!editing) {
                viewSize = viewSize == 11 ? 5 : viewSize + 2;
                BuildBoard();
                UpdateSettingsTexts();
            }
            return;
        }
        size = size >= 6 ? 3 : size + 1;
        line = size;
        depth = DefaultDepth(size);
        ApplySizeChange();
    }

    void OnLineClick() {
        if(screen != Screen::BENCH) {
            if(editing) {
                ArraySequence<Move> shape;
                for(int r = 0; r < 5; r++) {
                    for(int c = 0; c < 5; c++) {
                        if(draft[r * 5 + c]) {
                            shape.Append({r, c});
                        }
                    }
                }
                if(shape.empty()) {
                    statusLabel.setText("Select at least one cell");
                    return;
                }
                board.SetShape(shape);
                ResetBoard();
                statusLabel.setText("Shape saved (" + std::to_string(shape.GetLength()) +
                                    " cells). Build it with X or O.");
                return;
            }
            editing = true;
            hasRecommendation = false;
            gameOver = false;
            statusLabel.setText("Draw on the grid, then press APPLY SHAPE");
            UpdateSettingsTexts();
            BuildBoard();
            return;
        }
        line = line >= size ? 3 : line + 1;
        if(line > size) {
            line = size;
        }
        ApplySizeChange();
    }

    void OnDepthClick() {
        if(screen != Screen::BENCH) {
            playDepth = playDepth == 3 ? 1 : playDepth + 1;
            UpdateSettingsTexts();
            return;
        }
        depth = depth >= 9 ? 1 : depth + 1;
        UpdateSettingsTexts();
    }

    void OnRadiusClick() {
        if(screen != Screen::BENCH) {
            return;
        }
        if(radius == RADIUS_ALL) {
            radius = 1;
        } else if(radius >= 3) {
            radius = RADIUS_ALL;
        } else {
            radius++;
        }
        UpdateSettingsTexts();
    }

    void OnAlgorithmClick() {
        algorithm = algorithm == Algorithm::MINIMAX ? Algorithm::ALPHABETA : Algorithm::MINIMAX;
        UpdateSettingsTexts();
    }

    void OnTableClick() {
        if(tableType == TableType::NONE) {
            tableType = TableType::HASH;
        } else if(tableType == TableType::HASH) {
            tableType = TableType::TREE;
        } else {
            tableType = TableType::NONE;
        }
        UpdateSettingsTexts();
    }

    void BuildBoard() {
        cells.Clear();
        float cellSize = std::min(80.0f, BOARD_AREA / GridSize());
        for(int row = 0; row < GridSize(); row++) {
            for(int col = 0; col < GridSize(); col++) {
                auto cell = std::make_unique<Button>("", cellSize - 4.0f, cellSize - 4.0f);
                cell->setPosition(BOARD_X + col * cellSize, BOARD_Y + row * cellSize);
                cell->setOnClick(std::bind(&TttWindow::OnCellClick, this, row, col));
                cells.Append(std::move(cell));
            }
        }
        RefreshBoard();
    }

    void RefreshBoard() {
        if(!editing) {
            hintLabel.setText("Wheel: up/down   Shift+wheel: left/right\nTop left: " + std::to_string(top) +
                              ", " + std::to_string(left));
        } else {
            hintLabel.setText("5 x 5 shape editor");
        }
        for(int row = 0; row < GridSize(); row++) {
            for(int col = 0; col < GridSize(); col++) {
                Button& cell = *cells[row * GridSize() + col];
                if(editing) {
                    cell.setText(draft[row * 5 + col] ? "X" : "");
                    cell.setColor(draft[row * 5 + col] ? Colors::ELEMENT : Colors::BUTTON_FILL);
                    continue;
                }
                CellState value = board.Get(top + row, left + col);
                if(value == CellState::Cross) {
                    cell.setText("X");
                    cell.setColor(Colors::ELEMENT);
                } else if(value == CellState::Nought) {
                    cell.setText("O");
                    cell.setColor(Colors::CELL_O);
                } else {
                    cell.setText("");
                    cell.setColor(Colors::BUTTON_FILL);
                }
                if(hasRecommendation && recommended.row == top + row && recommended.col == left + col) {
                    cell.setText("?");
                    cell.setColor(Colors::CELL_BEST);
                }
            }
        }
    }

    void ResetBoard() {
        board.Clear();
        top = left = -(viewSize / 2);
        rowRemainder = colRemainder = 0;
        editing = false;
        UpdateSettingsTexts();
        gameOver = false;
        hasRecommendation = false;
        infoLabel.setText("");
        if(screen == Screen::PLAY) {
            statusLabel.setText("Your move (X)");
        } else {
            statusLabel.setText("Click a cell: empty -> X -> O -> empty");
        }
        BuildBoard();
    }

    bool CheckEnd() {
        CellState winner = board.Winner();
        if(winner == CellState::Cross) {
            statusLabel.setText(screen == Screen::PLAY ? "You win!" : "X wins");
        } else if(winner == CellState::Nought) {
            statusLabel.setText(screen == Screen::PLAY ? "Computer wins" : "O wins");
        } else if(board.IsFull()) {
            statusLabel.setText("Draw");
        } else {
            return false;
        }
        gameOver = true;
        return true;
    }

    void OnCellClick(int row, int col) {
        if(editing) {
            draft[row * 5 + col] = !draft[row * 5 + col];
            RefreshBoard();
            return;
        }
        row += top;
        col += left;
        if(screen == Screen::PLAY) {
            OnPlayClick(row, col);
        } else if(screen == Screen::ANALYSIS) {
            OnAnalysisClick(row, col);
        }
    }

    void OnPlayClick(int row, int col) {
        if(gameOver || board.Get(row, col) != CellState::Empty) {
            return;
        }
        board.Place(row, col, CellState::Cross);
        if(!CheckEnd()) {
            BoardSearcher<InfiniteBoard, std::string> searcher(algorithm, tableType, playDepth, 1);
            SearchResult result = searcher.Recommend(board, CellState::Nought);
            if(result.found) {
                board.Place(result.move.row, result.move.col, CellState::Nought);
            }
            infoLabel.setText(FormatResult(result, searcher.GetTableSize()));
            if(!CheckEnd()) {
                statusLabel.setText("Your move (X)");
            }
        }
        RefreshBoard();
    }

    void OnAnalysisClick(int row, int col) {
        CellState value = board.Get(row, col);
        if(value == CellState::Empty) {
            board.Place(row, col, CellState::Cross);
        } else if(value == CellState::Cross) {
            board.Erase(row, col);
            board.Place(row, col, CellState::Nought);
        } else {
            board.Erase(row, col);
        }
        hasRecommendation = false;
        gameOver = false;
        infoLabel.setText("");
        if(!CheckEnd()) {
            statusLabel.setText("Click a cell: empty -> X -> O -> empty");
        }
        RefreshBoard();
    }

    void OnRecommendClick() {
        if(editing) {
            return;
        }
        if(board.Winner() != CellState::Empty || board.IsFull()) {
            statusLabel.setText("The game is over, nothing to recommend");
            return;
        }
        BoardSearcher<InfiniteBoard, std::string> searcher(algorithm, tableType, playDepth, 1);
        SearchResult result = searcher.Recommend(board, CellState::Nought);
        hasRecommendation = result.found;
        recommended = result.move;
        statusLabel.setText("O should play: row " + std::to_string(result.move.row) + ", col " +
                            std::to_string(result.move.col));
        infoLabel.setText(FormatResult(result, searcher.GetTableSize()));
        RefreshBoard();
    }

    void OnRandomClick() {
        if(editing) {
            return;
        }
        board.Clear();
        std::mt19937 generator(std::random_device{}());
        std::uniform_int_distribution<int> pick(0, viewSize - 1);
        for(int i = 0; i < 6 && board.Winner() == CellState::Empty;) {
            int row = top + pick(generator);
            int col = left + pick(generator);
            if(board.Get(row, col) == CellState::Empty) {
                board.Place(row, col, i % 2 ? CellState::Nought : CellState::Cross);
                i++;
            }
        }
        hasRecommendation = false;
        gameOver = false;
        infoLabel.setText("");
        if(!CheckEnd()) {
            statusLabel.setText("Random position, press RECOMMEND");
        }
        RefreshBoard();
    }

    void OnClearClick() {
        if(editing) {
            draft.assign(25, false);
            RefreshBoard();
            return;
        }
        ResetBoard();
    }

    void OnRunClick() {
        searchRows = RunSearchBenchmark(Board(size, line), depth, GetRadius());
        dictRows = RunDictionaryBenchmark(DICT_BENCH_COUNT);
        BuildBenchLabels();
        statusLabel.setText("Done. Bars: log scale of time. Press SAVE CSV to export");
    }

    void OnSaveClick() {
        if(searchRows.empty()) {
            statusLabel.setText("Nothing to save, press RUN first");
            return;
        }
        WriteSearchCsv(searchRows, "bench_search.csv");
        WriteDictionaryCsv(dictRows, "bench_dictionary.csv");
        statusLabel.setText("Saved to bench_search.csv and bench_dictionary.csv");
    }

    void BuildBenchLabels() {
        searchLabels.Clear();
        dictLabels.Clear();
        for(size_t i = 0; i < searchRows.GetLength(); i++) {
            const BenchRow& row = searchRows[i];
            std::stringstream ss;
            ss << row.name << " nodes=" << row.nodes << " hits=" << row.hits << " " << std::fixed
               << std::setprecision(2) << row.ms << "ms";
            auto label = std::make_unique<Label>(ss.str());
            label->setPosition(50.0f, 200.0f + i * 32.0f);
            searchLabels.Append(std::move(label));
        }
        for(size_t i = 0; i < dictRows.GetLength(); i++) {
            const DictBenchRow& row = dictRows[i];
            std::stringstream ss;
            ss << row.name << " " << row.order << " n=" << row.count << " " << std::fixed
               << std::setprecision(2) << row.ms << "ms";
            auto label = std::make_unique<Label>(ss.str());
            label->setPosition(50.0f + (i % 2) * 400.0f, 440.0f + (i / 2) * 32.0f);
            dictLabels.Append(std::move(label));
        }
    }

    void ClearBench() {
        searchRows.Clear();
        dictRows.Clear();
        searchLabels.Clear();
        dictLabels.Clear();
    }

    void RequestScreen(Screen next) {
        pendingScreen = next;
        hasPendingScreen = true;
    }

    void ShowScreen(Screen next) {
        screen = next;
        editing = false;
        UpdateSettingsTexts();
        while(actionLayout.getWidgetCount() > 0) { actionLayout.removeLast(); }
        menuLayout.setVisible(next == Screen::MENU);
        settingsLayout.setVisible(next != Screen::MENU);
        actionLayout.setVisible(next != Screen::MENU);
        cells.Clear();
        ClearBench();
        hintLabel.setText("");

        if(next == Screen::MENU) {
            titleLabel.setText("TIC TAC TOE");
            statusLabel.setText("");
            infoLabel.setText("");
        } else if(next == Screen::PLAY) {
            titleLabel.setText("PLAY VS COMPUTER");
            actionLayout.append(btnNew);
            actionLayout.append(btnBack);
            ResetBoard();
        } else if(next == Screen::ANALYSIS) {
            titleLabel.setText("ANALYSIS");
            actionLayout.append(btnRecommend);
            actionLayout.append(btnRandom);
            actionLayout.append(btnClear);
            actionLayout.append(btnBack);
            ResetBoard();
        } else {
            titleLabel.setText("BENCHMARK");
            actionLayout.append(btnRun);
            actionLayout.append(btnSave);
            actionLayout.append(btnBack);
            statusLabel.setText("Press RUN: all 6 modes solve the empty board with current settings");
            infoLabel.setText("");
            hintLabel.setText("Big N with big DEPTH can take a long time without alpha-beta");
        }
    }

    void UpdateView(sf::Vector2u pixels) {
        if(pixels.x == 0 || pixels.y == 0) {
            return;
        }
        float windowRatio = static_cast<float>(pixels.x) / pixels.y;
        float viewRatio = Window::WIDTH / Window::HEIGHT;
        float sizeX = 1.0f;
        float sizeY = 1.0f;
        if(windowRatio > viewRatio) {
            sizeX = viewRatio / windowRatio;
        } else {
            sizeY = windowRatio / viewRatio;
        }
        sf::View view(sf::FloatRect({0.0f, 0.0f}, {Window::WIDTH, Window::HEIGHT}));
        view.setViewport(sf::FloatRect({(1.0f - sizeX) / 2, (1.0f - sizeY) / 2}, {sizeX, sizeY}));
        window.setView(view);
    }

    sf::Event ToLogical(const sf::Event& event) const {
        if(const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
            sf::Vector2f point = window.mapPixelToCoords(mouse->position);
            sf::Event::MouseButtonPressed mapped{mouse->button,
                                                 {static_cast<int>(point.x), static_cast<int>(point.y)}};
            return mapped;
        }
        return event;
    }

    void ScrollWheel(const sf::Event::MouseWheelScrolled& wheel, bool shift) {
        bool horizontal = wheel.wheel == sf::Mouse::Wheel::Horizontal || shift;
        int& origin = horizontal ? left : top;
        float& remainder = horizontal ? colRemainder : rowRemainder;
        remainder -= wheel.delta;
        int steps = static_cast<int>(remainder);
        remainder -= steps;
        origin =
            static_cast<int>(std::clamp(static_cast<long long>(origin) + steps, -2147483600LL, 2147483600LL));
    }

    void HandleEvent(const sf::Event& rawEvent) {
        sf::Event event = ToLogical(rawEvent);
        if(screen == Screen::MENU) {
            menuLayout.handleEvent(event);
            return;
        }
        if(!editing && screen != Screen::BENCH) {
            if(const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
                using Key = sf::Keyboard::Key;
                bool shift =
                    sf::Keyboard::isKeyPressed(Key::LShift) || sf::Keyboard::isKeyPressed(Key::RShift);
                ScrollWheel(*wheel, shift);
                RefreshBoard();
                return;
            }
            if(const auto* key = event.getIf<sf::Event::KeyPressed>()) {
                using Key = sf::Keyboard::Key;
                if(key->code == Key::Left) {
                    left--;
                }
                if(key->code == Key::Right) {
                    left++;
                }
                if(key->code == Key::Up) {
                    top--;
                }
                if(key->code == Key::Down) {
                    top++;
                }
                left = std::clamp(left, -2147483600, 2147483600);
                top = std::clamp(top, -2147483600, 2147483600);
                RefreshBoard();
            }
        }
        if(settingsLayout.handleEvent(event) || actionLayout.handleEvent(event)) {
            return;
        }
        for(size_t i = 0; i < cells.GetLength(); i++) {
            if(cells[i]->handleEvent(event)) {
                return;
            }
        }
    }

    void DrawBars() {
        float maxWidth = 500.0f;
        for(size_t i = 0; i < searchRows.GetLength(); i++) {
            double microseconds = searchRows[i].ms * 1000.0;
            float width = static_cast<float>(40.0 * std::log10(1.0 + microseconds));
            if(width > maxWidth) {
                width = maxWidth;
            }
            sf::RectangleShape bar;
            bar.setSize({std::max(width, 2.0f), 20.0f});
            bar.setPosition({700.0f, 206.0f + i * 32.0f});
            bar.setFillColor(Colors::BAR);
            window.draw(bar);
        }
    }

    void Draw() {
        window.clear(Colors::BACKGROUND);
        titleLabel.draw(window);
        menuLayout.draw(window);
        settingsLayout.draw(window);
        actionLayout.draw(window);
        for(auto& cell : cells) { cell->draw(window); }
        if(screen == Screen::BENCH) {
            for(auto& label : searchLabels) { label->draw(window); }
            for(auto& label : dictLabels) { label->draw(window); }
            DrawBars();
        }
        statusLabel.draw(window);
        infoLabel.draw(window);
        hintLabel.draw(window);
        window.display();
    }

    void LoadFont() {
        if(font.openFromFile("arial.ttf")) {
            return;
        }
        if(font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
            return;
        }
        throw std::runtime_error("Failed NOT open font: put arial.ttf next to the program");
    }

   public:
    TttWindow(size_t width, size_t height, const std::string& title) {
        draft.assign(25, false);
        window.create(sf::VideoMode({static_cast<unsigned int>(width * WINDOW_SCALE),
                                     static_cast<unsigned int>(height * WINDOW_SCALE)}),
                      title);
        UpdateView(window.getSize());
        LoadFont();
        Widget::getDefaultFont() = font;

        titleLabel.setPosition(ElementPositions::TITLE_X, ElementPositions::TITLE_Y);
        statusLabel.setPosition(ElementPositions::RESULT_X, ElementPositions::RESULT_Y);
        infoLabel.setPosition(ElementPositions::RESULT_X, ElementPositions::RESULT_Y + 35.0f);
        hintLabel.setPosition(BOARD_X + BOARD_AREA + 20.0f, BOARD_Y);

        menuLayout.append(btnPlay);
        menuLayout.append(btnAnalysis);
        menuLayout.append(btnBench);
        btnPlay.setOnClick(std::bind(&TttWindow::RequestScreen, this, Screen::PLAY));
        btnAnalysis.setOnClick(std::bind(&TttWindow::RequestScreen, this, Screen::ANALYSIS));
        btnBench.setOnClick(std::bind(&TttWindow::RequestScreen, this, Screen::BENCH));

        settingsLayout.append(btnSize);
        settingsLayout.append(btnLine);
        settingsLayout.append(btnDepth);
        settingsLayout.append(btnRadius);
        settingsLayout.append(btnAlgorithm);
        settingsLayout.append(btnTable);
        btnSize.setOnClick(std::bind(&TttWindow::OnSizeClick, this));
        btnLine.setOnClick(std::bind(&TttWindow::OnLineClick, this));
        btnDepth.setOnClick(std::bind(&TttWindow::OnDepthClick, this));
        btnRadius.setOnClick(std::bind(&TttWindow::OnRadiusClick, this));
        btnAlgorithm.setOnClick(std::bind(&TttWindow::OnAlgorithmClick, this));
        btnTable.setOnClick(std::bind(&TttWindow::OnTableClick, this));
        UpdateSettingsTexts();

        btnNew.setOnClick(std::bind(&TttWindow::OnClearClick, this));
        btnRecommend.setOnClick(std::bind(&TttWindow::OnRecommendClick, this));
        btnRandom.setOnClick(std::bind(&TttWindow::OnRandomClick, this));
        btnClear.setOnClick(std::bind(&TttWindow::OnClearClick, this));
        btnRun.setOnClick(std::bind(&TttWindow::OnRunClick, this));
        btnSave.setOnClick(std::bind(&TttWindow::OnSaveClick, this));
        btnBack.setOnClick(std::bind(&TttWindow::RequestScreen, this, Screen::MENU));

        ShowScreen(Screen::MENU);
    }

    void run() {
        while(window.isOpen()) {
            while(auto event = window.pollEvent()) {
                if(event->is<sf::Event::Closed>()) {
                    window.close();
                }
                if(const auto* resized = event->getIf<sf::Event::Resized>()) {
                    UpdateView(resized->size);
                }
                HandleEvent(*event);
            }
            if(hasPendingScreen) {
                hasPendingScreen = false;
                ShowScreen(pendingScreen);
            }
            Draw();
        }
    }
};