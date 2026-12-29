#include "../../include/ttp2/helpers/asn1_helpers.h"

#include <stdexcept>
#include <tablog_registry.h>
#include <tablog.h>

#include <string>
#include <cstring>
#include <vector>
#include <stdint.h>
#include <arrow/api.h>
#include <arrow/ipc/api.h>
#include <arrow/io/api.h>
#include <arrow/csv/api.h>
#include <arrow/buffer.h>
#include <arrow/io/memory.h>
#include <arrow/ipc/writer.h>
#include <arrow/result.h>
#include <arrow/status.h>

extern "C" {
#include <libtasn1.h>
extern const asn1_static_node packets_asn1_tab[];
}

using namespace std;

namespace ttp2 {
  asn1_node Asn1Helpers::asn1EncodePayload(std::string payload, asn1_node packet, const char* asn1Key) {
    int status = asn1_write_value(packet, asn1Key, payload.data(), static_cast<int>(payload.size()));

    if (status != ASN1_SUCCESS) {
      std::string asn1KeyString = asn1Key;
      tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 set " + asn1KeyString + " failed!");
    }

    return packet;
  }

  asn1_node Asn1Helpers::asn1EncodePayload(int payload, asn1_node packet, const char* asn1Key) {
    std::string payloadString = std::to_string(payload);
    int status = asn1_write_value(packet, asn1Key,
                              payloadString.c_str(), 0);

    if (status != ASN1_SUCCESS) {
      std::string asn1KeyString = asn1Key;
      tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 set " + asn1KeyString + " failed!");
    }

    return packet;
  }

  asn1_node Asn1Helpers::asn1EncodePayload(const uint8_t* buffer, int size, asn1_node packet, const char* asn1Key) {
    void* targetBuffer = const_cast<uint8_t*>(buffer);

    int status = asn1_write_value(packet, asn1Key, targetBuffer, size);

    if (status != ASN1_SUCCESS) {
      std::string asn1KeyString = asn1Key;
      tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 set " + asn1KeyString + " failed!");
    }

    return packet;
  }

  asn1_node Asn1Helpers::asn1EncodePayload(std::vector<std::string> payload, asn1_node packet, const char* asn1Key) {
    for (int index = 0; index < payload.size(); ++index) {
        int status = asn1_write_value(packet, asn1Key, "NEW", 1);
        if (status != ASN1_SUCCESS) {
            tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 failed to append element to " + std::string(asn1Key));
            return packet;
        }

        std::string elementKey = std::string(asn1Key) + ".?" + std::to_string(index + 1);
        status = asn1_write_value(packet, elementKey.c_str(), payload[index].c_str(), static_cast<int>(payload[index].size()));

        if (status != ASN1_SUCCESS) {
            tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 write failed for key: " + elementKey);
            break;
        }
    }
    return packet;
  }

  asn1_node Asn1Helpers::asn1EncodePayload(std::vector<int> payload, asn1_node packet, const char* asn1Key) {
    for (int index = 0; index < payload.size(); ++index) {
      int status = asn1_write_value(packet, asn1Key, "NEW", 1);
      if (status != ASN1_SUCCESS) {
        tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 failed to append element to " + std::string(asn1Key));
        return packet;
      }

      std::string elementKey = std::string(asn1Key) + ".?" + std::to_string(index + 1);

      std::string value = std::to_string(payload[index]);
      status = asn1_write_value(packet, elementKey.c_str(), value.c_str(), static_cast<int>(value.size()));

      if (status != ASN1_SUCCESS) {
        tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 write failed for key: " + elementKey);
        break;
      }
    }

    return packet;
  }

  asn1_node Asn1Helpers::asn1EncodePayload(bool payload, asn1_node packet, const char* asn1Key) {
    std::string payloadString = payload ? "TRUE" : "FALSE";
    int status = asn1_write_value(packet, asn1Key,
                              payloadString.c_str(), 0);

    if (status != ASN1_SUCCESS) {
      std::string asn1KeyString = asn1Key;
      tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 set " + asn1KeyString + " failed!");
    }

    return packet;
  }

  std::string Asn1Helpers::asn1DecodePayloadString(asn1_node packet, const char* asn1Key) {
    int payloadLen = 0;
    std::vector<char> payloadStr(payloadLen);
    asn1_read_value(packet, asn1Key, nullptr, &payloadLen);
    if (payloadLen > 0) {
      payloadStr.resize(payloadLen);
      asn1_read_value(packet, asn1Key, payloadStr.data(),
                      &payloadLen);
    }
    std::string result = "";
    result.assign(payloadStr.data(), payloadLen);
    return result;
  }

  int Asn1Helpers::asn1DecodePayloadInt(asn1_node packet, const char* asn1Key) {
    int payloadLen = 0;
    std::vector<char> payloadBytes(payloadLen);
    asn1_read_value(packet, asn1Key, nullptr, &payloadLen);
    if (payloadLen > 0) {
      payloadBytes.resize(payloadLen);
      asn1_read_value(packet, asn1Key, payloadBytes.data(),
                      &payloadLen);
    }
    return bytesToInt(payloadBytes, payloadLen);
  }

  int Asn1Helpers::bytesToInt(std::vector<char> bytes, int size) {
    int result = 0;
    for (int index = 0; index < size; index++)
    {
        result <<= 8;
        result |= (bytes[index] & 0xFF);
    }
    return result;
  }

  std::vector<uint8_t> Asn1Helpers::asn1DecodePayloadBuffer(asn1_node packet, const char* asn1Key) {
    int payloadLen = 0;
    int status = asn1_read_value(packet, asn1Key, nullptr, &payloadLen);
    std::vector<uint8_t> buffer(payloadLen);

    if (status == ASN1_MEM_ERROR && payloadLen > 0) {
        status = asn1_read_value(packet, asn1Key, buffer.data(), &payloadLen);
        return buffer;
    }
    return buffer;
  }

  std::vector<std::string> Asn1Helpers::asn1DecodePayloadStringVector(asn1_node packet, const char* asn1Key) {
    std::vector<std::string> result;
    int count = 0;
    int status = asn1_number_of_elements(packet, asn1Key, &count);
    if (status != ASN1_SUCCESS) {
        tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 failed to get element count for: " + std::string(asn1Key));
        return result;
    }

    result.reserve(count);
    for (int index = 1; index <= count; ++index) {
        std::string elementKey = std::string(asn1Key) + ".?" + std::to_string(index);
        int len = 0;
        status = asn1_read_value(packet, elementKey.c_str(), nullptr, &len);

        if (status != ASN1_MEM_ERROR && status != ASN1_SUCCESS) {
            tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 failed reading length for element: " + elementKey);
            continue;
        }
        
        std::string item(len, '\0');
        status = asn1_read_value(packet, elementKey.c_str(), item.data(), &len);
        if (status != ASN1_SUCCESS) {
            tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 failed reading value for element: " + elementKey);
            continue;
        }

        result.push_back(std::move(item));
    }

    return result;
  }

  std::vector<int> Asn1Helpers::asn1DecodePayloadIntVector(asn1_node packet, const char* asn1Key) {
    std::vector<int> result;
    int count = 0;

    int status = asn1_number_of_elements(packet, asn1Key, &count);

    if (status != ASN1_SUCCESS) {
      tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 failed to get element count for: " + std::string(asn1Key));
      return result;
    }

    result.reserve(count);

    for (int index = 1; index <= count; ++index) {
      std::string elementKey = std::string(asn1Key) + ".?" + std::to_string(index);

      int len = 0;
      status = asn1_read_value(packet, elementKey.c_str(), nullptr, &len);

      if (status != ASN1_MEM_ERROR && status != ASN1_SUCCESS) {
        continue;
      }

      std::string item(len, '\0');
      status = asn1_read_value(packet, elementKey.c_str(), item.data(), &len);
      if (status != ASN1_SUCCESS) {
        continue;
      }

      try {
        result.push_back(std::stoi(item));
      }
      catch (const std::exception&) {
        tablog::TablogRegistry::getInstance().get("TTP2")->log(tablog::ERROR, "ASN1 failed converting INTEGER for element: " + elementKey);
      }
    }

    return result;
  }

  bool Asn1Helpers::asn1DecodePayloadBool(asn1_node packet, const char* asn1Key) {
    int payloadLen = 0;
    std::vector<char> payloadBytes(payloadLen);
    asn1_read_value(packet, asn1Key, nullptr, &payloadLen);
    if (payloadLen > 0) {
      payloadBytes.resize(payloadLen);
      asn1_read_value(packet, asn1Key, payloadBytes.data(),
                      &payloadLen);
    }
    if (!payloadBytes.empty() && (payloadBytes[0] == 'T' || payloadBytes[0] == 't')) {
      return true;
    }
    return false;
  }

  std::shared_ptr<arrow::Buffer> Asn1Helpers::tableToBuffer(const std::shared_ptr<arrow::Table>& table) {
    // Create output buffer with table structure
    std::shared_ptr<arrow::io::BufferOutputStream> outputStream = *arrow::io::BufferOutputStream::Create();

    auto options = arrow::ipc::IpcWriteOptions::Defaults();
    options.codec = *arrow::util::Codec::Create(arrow::Compression::LZ4_FRAME);
    std::shared_ptr<arrow::ipc::RecordBatchWriter> streamWriter = *arrow::ipc::MakeStreamWriter(outputStream, table->schema(), options);
    arrow::Status status = streamWriter->WriteTable(*table);

    if (!status.ok()) {
      throw std::invalid_argument("Something went wrong while writing the structure!");
      return nullptr;
    }
      
    streamWriter->Close();
    arrow::Result<std::shared_ptr<arrow::Buffer>> buffer = outputStream->Finish();

    if (!buffer.ok()) {
      throw std::invalid_argument("Something went wrong while converting table to buffer!");
      return nullptr;
    }

    return std::move(buffer).ValueUnsafe();
  }

  std::shared_ptr<arrow::Table> Asn1Helpers::bufferToTable(const uint8_t* rawData, int64_t dataSize) {
    arrow::BufferBuilder bufferBuilder;
    arrow::Status allocStatus = bufferBuilder.Resize(dataSize);
    if (!allocStatus.ok()) {
      throw std::invalid_argument("Buffer allocation failed in bufferToTable");
      return arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{});
    }

    // Make a physical copy so that the data isn't deleted. (That would lead to a shared_ptr with a table that points to no real data)
    arrow::Status appendStatus = bufferBuilder.Append(reinterpret_cast<const uint8_t*>(rawData), dataSize);
    if (!appendStatus.ok()) {
      throw std::invalid_argument("Failed to append raw data to buffer");
      return arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{});
    }

    std::shared_ptr<arrow::Buffer> buffer;
    arrow::Status finishStatus = bufferBuilder.Finish(&buffer);
    if (!finishStatus.ok()) {
      throw std::invalid_argument("Failed to finish buffer building");
      return arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{});
    }

    std::shared_ptr<arrow::io::InputStream> inputStream = std::make_shared<arrow::io::BufferReader>(buffer);

    arrow::Result<std::shared_ptr<arrow::ipc::RecordBatchStreamReader>> streamReaderResult = arrow::ipc::RecordBatchStreamReader::Open(inputStream);
    if (!streamReaderResult.ok()) {
      throw std::invalid_argument("Open input stream failed in bufferToTable");
      return arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{});
    }
    std::shared_ptr<arrow::ipc::RecordBatchStreamReader> streamReader = std::move(streamReaderResult).ValueUnsafe();

    arrow::Result<std::shared_ptr<arrow::Table>> tableResult = streamReader->ToTable();
    if (!tableResult.ok()) {
      throw std::invalid_argument("Create table failed in bufferToTable");
      return arrow::Table::Make(arrow::schema({}), std::vector<std::shared_ptr<arrow::Array>>{});
    }

    return *tableResult;
  }

  template <typename T>
  std::vector<uint8_t> structToBytes(const T& data) {
    std::vector<uint8_t> bytes(sizeof(T));
    std::memcpy(bytes.data(), &data, sizeof(T));
    return bytes;
  }

  template <typename T>
  T bytesToStruct(const std::vector<uint8_t>& bytes) {
    T data;
    std::memcpy(&data, bytes.data(), sizeof(T));
    return data;
  }
}
