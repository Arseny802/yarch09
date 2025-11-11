#pragma once
#include <set>
#include <string>

namespace bionicpro::reports {

struct KafkaConfig {
  std::string kafka_brokers = "kafka:9092";
  std::set<std::string> kafka_topics = {"crm-postgres.public.customers-cdc"};
};

}  // namespace bionicpro::reports
