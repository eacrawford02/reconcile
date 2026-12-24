#include <iostream>
#include <string>
#include <algorithm>

#include <ncurses.h>

#include "statement_importer.hpp"
#include "table.hpp"
#include "table_array.hpp"
#include "table_view_array.hpp"
#include "prompt.hpp"
#include "config.hpp"
#include "input.hpp"
#include "ledger_stream.hpp"
#include "formatter.hpp"

int main(int argc, char* argv[]) {
  if (argc == 1) {
    std::cout << "Usage: reconcile csv_file1 [csv_file2 ...]\n";
    exit(0);
  }

  try {
    Config::instance();
  } catch (std::runtime_error e) {
    std::cerr << e.what();
    return 1;
  }

  StatementImporter importer;

  TableArray tableArray;
  for (int i = 1; i < argc; i++) {
    std::string statement{argv[i]};
    tableArray.push_back(Table{statement, importer.descriptor(statement)});
  }
  // Increment iterator to skip header when sorting rows in table
  for (auto& table : tableArray) std::sort(++table.begin(), table.end());

  // Configure ncurses
  initscr();
  start_color();
  init_pair(1, COLOR_BLACK, COLOR_WHITE); // Focused row cursor colour pair
  init_pair(2, COLOR_BLACK, 8); // Unfocused row cursor colour pair
  init_pair(3, 8, COLOR_BLACK); // Hint colour pair
  cbreak();
  keypad(stdscr, TRUE);
  noecho();
  refresh();

  // Allocate sceen space for main application windows
  //int height = LINES;
  //int width = COLS;
  //getmaxyx(stdscr, height, width);
  const int promptHeight = 7;
  const int tableHeight = LINES - promptHeight;
  //const int commandY = height - commandHeight;

  // TODO: handle terminal resizing
  // Create windows
  WINDOW* tableContent = newwin(tableHeight, COLS, 0, 0);
  WINDOW* promptBorder = newwin(promptHeight, COLS, tableHeight, 0);
  WINDOW* promptContent = derwin(promptBorder, promptHeight - 2, COLS - 2,
      1, 1);

  box(promptBorder, 0, 0);
  wrefresh(promptBorder);
  keypad(promptContent, TRUE);

  TableViewArray tableViewArray{tableArray, tableContent};
  Prompt prompt{promptContent};

  Input input{tableViewArray, prompt, Config::instance().ledgerAccounts()};

  input.evaluate();

  // Open the output file and insert Ledger-formatted transactions from tables
  std::string outputFile{Config::instance().outputFile()};
  LedgerStream ledgerOutput{outputFile, Config::instance().outputDateFormat()};
  ledgerOutput << Formatter{tableArray};

  delwin(tableContent);
  delwin(promptBorder);
  delwin(promptContent);
  endwin();

  return 0;
}
