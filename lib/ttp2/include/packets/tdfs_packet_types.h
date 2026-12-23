#ifndef TDFS_PACKET_TYPES_H
#define TDFS_PACKET_TYPES_H

#include <string>
#include <vector>
#include <memory>
#include <arrow/table.h>

namespace ttp2::Packet {
  namespace Tdfs {
    struct FloatingNode {
      bool isFloating = true;
    };
    
    struct Ls {
      int requestId = 0;
      std::string directory = "";
    };

    struct LsSolution {
      int requestId = 0;
      std::vector<std::string> content = {};
      bool status = true;
    };

    struct CopyFromLocal {
      int requestId = 0;
    	std::string fromFilePath = "";
    	std::string toFilePath = "";
      unsigned int start = 0;
    	unsigned int end = 0;
    	std::shared_ptr<arrow::Table> payload = arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{}, 0);
    };

    struct Mkdir {
      int requestId = 0;
      std::string dirPath = "";
      std::string currentDirPath = "";
      bool status = true;
      bool createOnNode = false;
    };

    struct Cd {
      int requestId = 0;
      std::string dirPath = "";
      std::string currentDirPath = "";
      bool status = true;
    };

    struct Rm {
      int requestId = 0;
      std::string path = "";
      bool recursive = false;
      bool status = true;
    };

    struct Error {
      int requestId = 0;
      std::string message = "";
      int code = 0;
      bool status = true;
    };

    struct CopyToLocal {
    	int requestId;
    	std::string fromFilePath;
    	std::string toFilePath;
    	std::shared_ptr<arrow::Table> payload = arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{}, 0);
    };
  }
}

#endif
