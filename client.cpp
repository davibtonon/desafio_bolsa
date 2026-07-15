#include <chrono>
#include <csignal>
#include <iostream>
#include <mqtt/async_client.h>
#include <mqtt/ssl_options.h>
#include <nlohmann/json.hpp>
#include <random>
#include <thread>

using json = nlohmann::json;

const std::string BROKER_ADDRESS = "ssl://localhost:8883";
const std::string CLIENT_ID = "esp32-simulado-cpp";
const std::string TOPIC = "nersec/telemetria/esp32";

const std::string CA_CERT = "certs/ca.crt";
const std::string CLIENT_CERT = "certs/client.crt";
const std::string CLIENT_KEY = "certs/client.key";

volatile std::sig_atomic_t g_running = 1;

void handle_sigint(int) { g_running = 0; }

int main() {

  std::signal(SIGINT, handle_sigint);

  mqtt::async_client client(BROKER_ADDRESS, CLIENT_ID);

  mqtt::ssl_options sslopts;
  sslopts.set_trust_store(CA_CERT);
  sslopts.set_key_store(CLIENT_CERT);
  sslopts.set_private_key(CLIENT_KEY);
  sslopts.set_enable_server_cert_auth(true);

  mqtt::connect_options connopts;
  connopts.set_ssl(sslopts);
  connopts.set_clean_session(true);
  connopts.set_keep_alive_interval(60);

  // Para gerar número aleatórios
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<int> dist(0, 1000);

  try {
    std::cout << "Conectando ao broker" << BROKER_ADDRESS << "...\n";
    client.connect(connopts)->wait();
    std::cout << "Conectado!\n";

    while (g_running) {
      double temperatura = dist(gen) / 100;
      double humidity = dist(gen) / 100;
      double battery = dist(gen) / 100;

      json payload = {{"device_id", "esp32-sim-cpp"},
                      {"temperature", temperatura},
                      {"timestamp", std::time(nullptr)},
                      {"humidity", humidity},
                      {"battery", battery}

      };

      std::string msg = payload.dump();
      auto pubmsg = mqtt::make_message(TOPIC, msg);
      pubmsg->set_qos(1);
      client.publish(pubmsg)->wait();

      std::cout << "Publicado" << msg << std::endl;
      std::this_thread::sleep_for(std::chrono::seconds(5));
    }
    std::cout << "\nEncerrando...\n";
  } catch (const mqtt::exception &exc) {

    std::cerr << "Erro MQTT:" << exc.what() << std::endl;
    return 1;
  }

  client.disconnect()->wait();
  return 0;
}
