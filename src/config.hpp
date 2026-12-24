#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <iostream>
#include <string>
#include <filesystem>
#include <cstdlib>
#include <locale>
#include <stdexcept>

#include "toml.hpp"

class Config {
public:
  static Config const& instance() {
    // Static variable should be inside static function so that it is only
    // constructed when it is first accessed, in effect lazily-loading the
    // Config object (recall that initialization of static class members occurs
    // before even main starts executing)
    static Config instance;
    return instance;
  }

  std::string dateFormat() const;
  std::string ledgerAccounts() const;
  std::string outputFile() const;
  std::string outputDateFormat() const;
  int outputIndentation() const;
  int outputMargin() const;
  toml::array accounts() const;
private:
  toml::table table;
  Config();
  Config(Config const& other) = delete; // No implicit copy constructor
  Config& operator=(Config const& other) = delete; // No implicit copy
						   // assignment operator
};

#endif
