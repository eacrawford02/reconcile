#ifndef FORMATTER_H
#define FORMATTER_H

#include <vector>
#include <string>
#include <algorithm>
#include <sstream>

#include "date.h"

#include "config.hpp"
#include "table.hpp"
#include "table_array.hpp"
#include "statement_importer.hpp"
#include "ledger_stream.hpp"

class Formatter {
public:
  Formatter(TableArray tables);
  friend LedgerStream& operator<<(LedgerStream& out,
				  Formatter const& formatter);
private:
  TableArray tables;
  std::string indentation;
  std::string margin;
  int amountAlignment;
  void formatRow(std::ostringstream& transaction, Table const& table,
		 int index) const;
};

#endif
