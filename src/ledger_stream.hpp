#ifndef LEDGER_STREAM_H
#define LEDGER_STREAM_H

#include <streambuf>
#include <fstream>
#include <ios>
#include <istream>
#include <ostream>
#include <string>
#include <sstream>
#include <chrono>

#include "date.h"

class LedgerBuffer : public std::streambuf {
public:
  bool open(std::string const& path);
  // Put area modifications
  void insert(std::streampos position, std::string const& data);
private:
  std::streampos seekoff(std::streamoff off, std::ios_base::seekdir dir,
			 std::ios_base::openmode which) override;
  std::streampos seekpos(std::streampos off,
			 std::ios_base::openmode which) override;
  int sync() override;
  int underflow() override;
  int uflow() override;
  std::streamsize xsgetn(char* s, std::streamsize count) override;
  std::streamsize xsputn(char const* s, std::streamsize count) override;
  int overflow(int ch = traits_type::eof()) override;
  // Delegate get/put area management to an STL type
  std::filebuf buffer;
};

class LedgerStream : public std::iostream {
public:
  LedgerStream(std::string const& outputFile, std::string dateFormat);
  void insert(std::chrono::year_month_day date, std::string const& block);
private:
  // Get area modifications in underlying LedgerBuffer
  std::streampos insertionPoint(std::chrono::year_month_day date);
  LedgerBuffer buffer;
  std::string dateFormat;
};

#endif
