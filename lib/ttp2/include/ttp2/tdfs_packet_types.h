#ifndef TDFS_PACKET_TYPES_H
#define TDFS_PACKET_TYPES_H

#include <string>
#include <vector>
#include <memory>
#include <arrow/table.h>

namespace ttp2::Packet {
  namespace tdfs {
    struct FloatingNode {
      bool isFloating = true;
    };
    
    struct Ls {
      std::string directory = "";
    };

    struct LsSolution {
      std::vector<std::string> content = {};
      bool status = true;
    };

    struct CopyFromLocal {
    	std::string fromFilePath = "";
    	std::string toFilePath = "";
      unsigned int start = 0;
    	unsigned int end = 0;
    	std::shared_ptr<arrow::Table> payload = arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{}, 0);
    };

    struct Mkdir {
      std::string dirPath = "";
      std::string currentDirPath = "";
      bool status = true;
      bool createOnNode = false;
    };

    struct Cd {
      std::string dirPath = "";
      std::string currentDirPath = "";
      bool status = true;
    };

    struct Rm {
      std::string path = "";
      bool recursive = false;
      bool status = true;
      bool removeOnNode = false;
    };

    struct Error {
      std::string message = "";
      int code = 0;
      bool status = true;
    };

    struct CopyToLocal {
    	std::string fromFilePath = "";
    	std::string toFilePath = "";
    	std::shared_ptr<arrow::Table> payload = arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{}, 0);
    };

    struct Snippet {
      std::string filePath = "";
    	std::vector<int> snippetIds = {};
      bool status = true;
    };

    struct Replication {
      std::string filePath = "";
      int snippetId = 0;
      int replicationId = 0;
    	std::shared_ptr<arrow::Table> payload = arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{}, 0);
    	std::string ip = "";
    	int port = 0;
      bool status = true;
    };
  }
}

#endif
