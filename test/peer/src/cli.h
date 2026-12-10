#ifndef CLI_H
#define CLI_H

#include <arrow/table.h>

namespace test {
  class Cli {
    public:
      Cli();
    private:
      std::shared_ptr<arrow::Table> openCsvFile();
  };
}

#endif
