#pragma once

#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "service_config.h"

namespace minio {
namespace s3 {
class Client;
}  // namespace s3
namespace creds {
class StaticProvider;
}  // namespace creds
}  // namespace minio

namespace bionicpro::reports {

class ReportLoader final {
 public:
  using OptionalContent = std::optional<std::string>;
  ReportLoader(const MinioConfig& minio_config);
  ~ReportLoader();

  OptionalContent load_report(long long user_id) const;

 private:
  const MinioConfig& minio_config_;

  std::unique_ptr<minio::s3::Client> minio_client_;
  std::unique_ptr<minio::creds::StaticProvider> provider_;
};

}  // namespace bionicpro::reports
