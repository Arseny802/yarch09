#include <argparse/argparse.hpp>
#include <string>

#include "auth/service.h"
#include "auth/service_config.h"

int main(int argc, char* argv[]) {
  argparse::ArgumentParser program("Bionic Pro Auth Service");
  bionicpro::auth::ServiceConfig config;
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

  program.add_argument("--keykloak-host-public")
      .help("Keykloak host")
      .default_value(config.keycloak_config.local.host)
      .store_into(config.keycloak_config.frontend.host);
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
      .help("Keykloak client_id of auth service")
      .default_value(config.keycloak_config.client_id)
      .store_into(config.keycloak_config.client_id);
  program.add_argument("--realm")
      .help("Keykloak realm")
      .default_value(config.keycloak_config.realm)
      .store_into(config.keycloak_config.realm);

  try {
    program.parse_args(argc, argv);
  } catch (const std::exception& err) {
    std::cerr << err.what() << std::endl;
    std::cerr << program;
    return EXIT_FAILURE;
  }

  config.keycloak_config.frontend.port = config.keycloak_config.local.port;
  config.keycloak_config.frontend.use_tls = config.keycloak_config.local.use_tls;

  bionicpro::auth::Service service(std::move(config));
  service.start();
  return EXIT_SUCCESS;
}