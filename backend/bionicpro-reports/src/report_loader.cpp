#include "reports/report_loader.h"

#include <fmt/chrono.h>
#include <miniocpp/client.h>
#include <spdlog/spdlog.h>

#include <memory>

namespace bionicpro::reports {
ReportLoader::ReportLoader(const MinioConfig& minio_config) : minio_config_(minio_config) {
  minio::s3::BaseUrl base_url;
  base_url.host = minio_config_.host;
  base_url.port = minio_config_.port;
  base_url.https = minio_config_.use_ssl;

  provider_ = std::make_unique<minio::creds::StaticProvider>(minio_config_.access_key,
                                                             minio_config_.secret_key);
  minio_client_ = std::make_unique<minio::s3::Client>(base_url, provider_.get());
}
ReportLoader::~ReportLoader() = default;

ReportLoader::OptionalContent ReportLoader::load_report(long long user_id) const {
  auto now = std::time(nullptr);
  auto date_str = fmt::format("{:%Y-%m-%d}", *std::localtime(&now));
  std::string object_name = fmt::format("reports/user_{}_{}.csv", user_id, date_str);

  std::stringstream file_data;
  minio::s3::GetObjectArgs args;
  args.bucket = minio_config_.bucket;
  args.object = object_name;
  args.datafunc = [&](minio::http::DataFunctionArgs args) -> bool {
    file_data << args.datachunk;
    return true;
  };

  spdlog::info("Loading report from MinIO: {}", object_name.c_str());
  minio::s3::GetObjectResponse response;
  try {
    response = minio_client_->GetObject(args);
  } catch (const std::exception& e) {
    spdlog::error("Failed to get object from MinIO: {}", e.what());
  }

  if (!response) {
    spdlog::error("Failed to get object from MinIO: {}", response.Error().String());
    return std::nullopt;
  }

  return file_data.str();
}

}  // namespace bionicpro::reports