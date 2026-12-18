#include "amount.hpp"

Amount::Amount(int64_t amount) : amount(amount) {}

Amount::Amount(std::string amount) {
  // Convert string representation of the amount into an integer, bypassing any
  // intermediary conversion to a float (e.g., with std::stof) to avoid loss of
  // information due to finite floating point precision
  std::locale locale; // Defaults to locale set by std::locale::global
  auto const& facet = std::use_facet<std::numpunct<char>>(locale);
  const char decimalPoint = facet.decimal_point();
  const char separator = facet.thousands_sep();
  std::string amountCents;
  int decimalIndex = amount.find(decimalPoint);
  int decimalPlaces = amount.size() - decimalIndex - 1;
  if (decimalIndex == std::string::npos) {
    // Simply copy the string character by character, ignoring any separators,
    // then pad the missing decimal places with two zeros to convert to value in
    // cents
    for (auto c : amount) {
      if (c != separator) amountCents.push_back(c);
    }
    amountCents.insert(amountCents.cend(), PADDING, '0');
  } else if (decimalPlaces <= PADDING) {
    // Simply copy the string character by character, ignoring any separators
    // and the decimal point, then pad missing decimal places (if there are any)
    // with zeros to convert to value in cents
    for (auto c : amount) {
      if (c != decimalPoint && c != separator) amountCents.push_back(c);
    }
    amountCents.insert(amountCents.cend(), PADDING - decimalPlaces, '0');
  } else {
    // If there more than two decimal places, we'll need to determine if the
    // amount needs to be rounded
    int hundredth = amount[decimalIndex + PADDING] - '0';
    int thousandth = amount[decimalIndex + PADDING + 1] - '0';
    bool hundredthOdd = (hundredth % 2) == 1;
    if (thousandth > 5 || (thousandth == 5 && hundredthOdd)) {
      // Round half to even
      char digit;
      bool carryPrev = true;
      int endIndex = amount[0] == '-' ? 1 : 0; // Ignore negative sign
      for (int i = decimalIndex + PADDING; i >= endIndex; i--) {
	digit = amount[i];
	if (digit == decimalPoint || digit == separator) continue;
	if (carryPrev) {
	  // Accumulate carry
	  if (digit == '9') {
	    digit = '0'; // Roll over
	  } else {
	    digit = digit + 1;
	    carryPrev = false;
	  }
	}
	amountCents.insert(0, 1, digit);
      }
      // If we carry through the entire amount string, tack a leading 1 onto the
      // number (not captured by the above loop since it only evaluates
      // characters already present in the amount string)
      if (carryPrev) amountCents.insert(0, 1, '1');
      // Finally, if there was a negative sign, add it to the new amount string
      if (endIndex == 1) amountCents.insert(0, 1, '-');
    } else {
      // Truncate
      for (int i = 0; i <= decimalIndex + PADDING; i++) {
	if (amount[i] != decimalPoint && amount[i] != separator) {
	  amountCents.push_back(amount[i]);
	}
      }
    }
  }
  this->amount = std::stoll(amountCents);
}

Amount::operator int64_t&() { return amount; }

Amount::operator int64_t() const { return amount; }

Amount::operator std::string() const {
  // Convert integer representation of the amount into a string. Note that we
  // can't rely on std::put_money since the string->int and int->string
  // conversions must be symmetrical (both within Amount and within Cell):
  // std::put_money would introduce additional ornamentation into the string
  // (e.g., '$', "CAD", etc.) that is not necessarily a part of the
  // user-supplied parse string. This would break any round trip conversions,
  // for example a split followed by a scroll, wherein the cell's contents go
  // from (raw )string->int->(formatted )string.  Here, the second conversion to
  // an int will fail since the formatted string that's passed to the Amount
  // constructor will contain non-numerical characters (unless the parse string
  // already contains those exact characters in the correct prefix/suffix
  // locations, in which case Cell::as<Amount> will strip them out, but that's
  // not a guarantee). Instead, the formatting of the string produced by this
  // function must always match that of the raw string in order for
  // Cell:as<Amount> to correctly parse it. In essence, this means that the
  // string representation of any numerical data (as designated by Table, where
  // this designation is given by casting a Cell to an Amount and supplying a
  // parse string) held in a table is formatted identically to how it appears in
  // the raw CSV input.
  std::locale locale; // Defaults to locale set by std::locale::global
  auto const& facet = std::use_facet<std::numpunct<char>>(locale);
  const char decimalPoint = facet.decimal_point();
  const char separator = facet.thousands_sep();
  std::string out = std::to_string(amount);
  // Ignore negative sign
  bool negative = out[0] == '-';
  if (negative) out.erase(0, 1);
  // Pad sub-dollar values with zeros
  if (out.size() <= PADDING) out.insert(0, (PADDING + 1) - out.size(), '0');
  int decimalIndex = out.size() - PADDING;
  out.insert(decimalIndex, 1, decimalPoint); // Add decimal point
  // Add separators
  for (int i = decimalIndex - 3; i > 0; i-=3) out.insert(i, 1, separator);
  return negative ? '-' + out : out; // Negative sign
}
