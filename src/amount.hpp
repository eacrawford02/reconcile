#ifndef AMOUNT_HPP
#define AMOUNT_HPP

#include <string>
#include <locale>

#define PADDING 2

class Amount {
public:
  Amount() {} // Default value is zero
  Amount(int64_t amount);
  Amount(std::string amount);
  // int conversion functions mean we don't have to implement our own arithmetic
  // operator overloads
  operator int64_t() const;
  operator int64_t&();
  operator std::string() const;
private:
  int64_t amount = 0;
};

#endif
