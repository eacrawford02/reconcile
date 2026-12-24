#include "ledger_stream.hpp"

constexpr int blockSize = 4096;

bool LedgerBuffer::open(std::string const& path) {
  std::ios::openmode mode = std::ios::in | std::ios::out | std::ios::binary;
  if (buffer.open(path, mode) == nullptr) {
    // File doesn't exist yet. First attempt at opening (prev line) will result
    // in a failure, the action if the file does not exist for the following
    // mode (append) is to create the new file (see table at
    // https://en.cppreference.com/cpp/io/basic_filebuf/open)
    buffer.open(path, std::ios::app);
    if (!buffer.is_open()) return false;
    // Now that the file has been created, it can be reopened under the desired
    // mode
    buffer.close();
    buffer.open(path, mode);
    if (!buffer.is_open()) return false;
  }
  return true;
}

void LedgerBuffer::insert(std::streampos position, std::string const& data) {
  // Cache the portion of the file that falls after the insertion point
  pubseekpos(position, std::ios::in);
  std::string tail;
  std::streamsize numRead;
  char block[blockSize];
  do {
    numRead = sgetn(block, blockSize);
    tail.append(block, numRead);
  } while(numRead >= blockSize);
  // Insert new data at the insertion point, overwriting any existing file data
  // that follows it in the put area
  pubseekpos(position, std::ios::out);
  sputn(data.c_str(), data.size());
  // Add the cached contents immediately following the new data, overwriting the
  // now-mangled region behind the put pointer
  sputn(tail.c_str(), tail.size());
  pubsync();
}

// Don't need default arguments for LedgerBuffer::seekoff or
// LedgerBuffer::seekpos since they sit behind the inherited
// std::streambuf::pubseekoff and std::streambuf::pubseekpos functions (the
// public interface), which already declare the same defaults
std::streampos LedgerBuffer::seekoff(std::streamoff off,
				     std::ios_base::seekdir dir,
				     std::ios_base::openmode which) {
  return buffer.pubseekoff(off, dir, which);
}

std::streampos LedgerBuffer::seekpos(std::streampos off,
				     std::ios_base::openmode which) {
  return buffer.pubseekpos(off, which);
}

int LedgerBuffer::sync() { return buffer.pubsync(); }

int LedgerBuffer::underflow() {
  // The base sgetc function will always defer to calling
  // LedgerBuffer::underflow since none of the get area pointers are available
  // in this derived class (std::streambuf::eback, gptr, and egptr will all
  // return null). This is because we choose not to maintain our own pointers
  // (and thus never call std::streambuf::setg), instead delegating all get area
  // duties to our instance of std::filebuf.
  return buffer.sgetc();
}

int LedgerBuffer::uflow() {
  // The base sbumpc function will always defer to calling LedgerBuffer::uflow
  // since none of the get area pointers are available in this derived class
  // (std::streambuf::eback, gptr, and egptr will all return null). This is
  // because we choose not to maintain our own pointers (and thus never call
  // std::streambuf::setg), instead delegating all get area duties to our
  // instance of std::filebuf.
  return buffer.sbumpc();
}

std::streamsize LedgerBuffer::xsgetn(char* s, std::streamsize count) {
  return buffer.sgetn(s, count);
}

std::streamsize LedgerBuffer::xsputn(char const* s,
				     std::streamsize count) {
  return buffer.sputn(s, count);
}

int LedgerBuffer::overflow(int ch) {
  if (!traits_type::eq_int_type(ch, traits_type::eof())) {
    char c = traits_type::to_char_type(ch);
    // The base sputc function will always defer to calling
    // LedgerBuffer::overflow since none of the put area pointers are available
    // in this derived class (std::streambuf::pbase, pptr, and epptr will all
    // return null). This is because we choose not to maintain our own pointers
    // (and thus never call std::streambuf::setp), instead delegating all put
    // area duties to our instance of std::filebuf.
    if (traits_type::eq_int_type(buffer.sputc(c), traits_type::eof())) {
      return traits_type::eof();
    }
  }
  return traits_type::not_eof(ch);
}

LedgerStream::LedgerStream(std::string const& path, std::string dateFormat) :
  std::iostream(&buffer), dateFormat{dateFormat} {
  if (!buffer.open(path)) setstate(std::ios::failbit);
}

void LedgerStream::insert(std::chrono::year_month_day date,
			  std::string const& block) {
  buffer.insert(insertionPoint(date), block);
}

std::streampos LedgerStream::insertionPoint(std::chrono::year_month_day date) {
  // Clear badbit, failbit, eofbit, etc. before attmpting to acquire the stream
  // position
  clear();
  seekg(0);
  std::streampos position = tellg();
  std::streampos lineStart;
  std::string line;
  while (std::getline(*this, line)) {
    // Record the position from before the most recent line was extracted since
    // we will insert in front of it
    lineStart = position;
    position = tellg(); // Position needs to be updated before potential skip
    std::istringstream dateStream{line};
    // FIXME: replace date library with std::chrono once Clang C++20 Calendar
    // extenstion is complete
    date::year_month_day ymd;
    // Skip lines that don't start with a date
    if (date::from_stream(dateStream, dateFormat.c_str(), ymd).fail()) continue;
    // Convert date::year_month_day back to std::chrono::year_month_day
    auto lineDate = std::chrono::year_month_day{std::chrono::sys_days{ymd}};
    if (lineDate > date) return lineStart;
  }
  return position;
}
