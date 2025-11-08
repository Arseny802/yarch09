#include <argparse/argparse.hpp>
#include <string>

#include "reports/service.h"
#include "reports/service_config.h"

int main(int argc, char* argv[]) {
  argparse::ArgumentParser program("Bionic Pro Reports Service");
  bionicpro::reports::ServiceConfig config;
  std::string client_id;

  program.add_argument("-p", "--port")
      .help("HTTP port to listen on")
      .scan<'i', int>()
      .default_value(config.port)
      .store_into(config.port);

  program.add_argument("-d", "--debug")
      .help("Is verbouse logging enabled")
      .implicit_value(true)
      .default_value(config.debug)
      .store_into(config.debug);

  program.add_argument("--keykloak-host")
      .help("Keykloak host")
      .default_value(config.keycloak_config.local.host)
      .store_into(config.keycloak_config.local.host);
  program.add_argument("--keykloak-port")
      .help("Keykloak port")
      .default_value(config.keycloak_config.local.port)
      .store_into(config.keycloak_config.local.port);

  program.add_argument("--redis-host")
      .help("Redis host")
      .default_value(config.redis_config.host)
      .store_into(config.redis_config.host);
  program.add_argument("--redis-port")
      .help("Redis port")
      .default_value(config.redis_config.port)
      .store_into(config.redis_config.port);

  program.add_argument("--client-id")
      .help("Keykloak client_id of reports service")
      .default_value(config.keycloak_config.client_id)
      .store_into(config.keycloak_config.client_id);
  program.add_argument("--client-secret")
      .help("Keykloak client_secret of reports service")
      .default_value(config.keycloak_config.client_secret)
      .store_into(config.keycloak_config.client_secret);
  program.add_argument("--realm")
      .help("Keykloak realm")
      .default_value(config.keycloak_config.realm)
      .store_into(config.keycloak_config.realm);

  program.add_argument("--minio-host")
      .help("MinIO host")
      .default_value(config.minio_config.host)
      .store_into(config.minio_config.host);

  program.add_argument("--minio-port")
      .help("MinIO port")
      .scan<'i', int>()
      .default_value(config.minio_config.port)
      .store_into(config.minio_config.port);

  program.add_argument("--minio-access-key")
      .help("MinIO access key")
      .default_value(config.minio_config.access_key)
      .store_into(config.minio_config.access_key);

  program.add_argument("--minio-secret-key")
      .help("MinIO secret key")
      .default_value(config.minio_config.secret_key)
      .store_into(config.minio_config.secret_key);

  program.add_argument("--minio-bucket")
      .help("MinIO bucket name")
      .default_value(config.minio_config.bucket)
      .store_into(config.minio_config.bucket);

  try {
    program.parse_args(argc, argv);
  } catch (const std::exception& err) {
    std::cerr << err.what() << std::endl;
    std::cerr << program;
    return EXIT_FAILURE;
  }

  bionicpro::reports::Service(std::move(config)).start();
  return EXIT_SUCCESS;
}