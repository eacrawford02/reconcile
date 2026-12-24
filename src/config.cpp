#include "config.hpp"

Config::Config() {
#ifdef DEBUG
  std::filesystem::path configFile{std::filesystem::current_path() / CONF};

  if (!std::filesystem::exists(configFile)) {
    throw std::runtime_error("Error: Could not find config file at path " +
			      configFile.string() + '\n');
  }
#else
  // Define config file and transaction map file paths
  std::filesystem::path configFile;
  if (char const* home = std::getenv("HOME")) {
    configFile = std::filesystem::path{home} / CONF;
  } else {
    throw std::runtime_error("Error: User's $HOME environment variable is not "
			     "set\n");
  }

  // If no config file exists at the expected path, attempt to copy the sample
  // config file that was installed along with the program
  if (!std::filesystem::exists(configFile)) {
    std::filesystem::path sampleConfigFile{SAMPLE_CONF};
    std::cerr << "Info: Could not find config file at path " << configFile;
    std::cerr << ", attempting to copy sample config file from ";
    std::cerr << sampleConfigFile << '\n';
    if (std::filesystem::exists(sampleConfigFile)) {
      if (!std::filesystem::exists(configFile.parent_path())) {
	try {
	  std::filesystem::create_directories(configFile.parent_path());
	} catch (std::filesystem::filesystem_error const& e) {
	  throw std::runtime_error(std::string("Error: Unable to create config "
		"file parent directory - ") + e.what() + '\n');
	}
      }

      try {
	std::filesystem::copy_file(sampleConfigFile, configFile);
      } catch (std::filesystem::filesystem_error const& e) {
	throw std::runtime_error(std::string("Error: Unable to copy sample "
	      "config file - ") + e.what() + '\n');
      }
    } else {
      throw std::runtime_error(std::string("Error: Could not find sample "
	    "config file at path ") + sampleConfigFile.string() + '\n');
    }
  }
#endif

  table = toml::parse_file(configFile.string());
  auto outputLocale =
    std::locale(table["output"]["format"]["locale"].value_or(""));
  std::locale::global(outputLocale);
}

std::string Config::dateFormat() const {
  return table["date_format"].value_or("");
}

std::string Config::ledgerAccounts() const {
  return table["ledger_accounts"].value_or("");
}

std::string Config::outputFile() const {
  return table["output"]["file"].value_or("");
}

std::string Config::outputDateFormat() const {
  return table["output"]["format"]["date_format"].value_or("");
}

int Config::outputIndentation() const {
  return table["output"]["format"]["indentation"].value_or(4);
}

int Config::outputMargin() const {
  return table["output"]["format"]["margin"].value_or(8);
}

toml::array Config::accounts() const {
  // Retrieve per-account config info
  toml::node_view<const toml::node> accounts = table["accounts"];
  if (!accounts.is_array_of_tables()) {
    throw std::runtime_error("No array of tables found in configuration file");
  }
  return *accounts.as_array();
}
