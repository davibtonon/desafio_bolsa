#include <chrono>
#include <ctime>
#include <iostream>
#include <mqtt/client.h>
#include <mqtt/message.h>
#include <nlohmann/json.hpp>
#include <sqlite3.h>
#include <thread>

using json = nlohmann::json;

std::string BROKER = "ssl://localhost:8883";
std::string CLIENT_ID = "receptor-cpp";
std::string TOPICO = "nersec/telemetria/+";

std::string CA_CERT = "certs/ca.crt";
std::string CLIENT_CERT = "certs/client.crt";
std::string CLIENT_KEY = "certs/client.key";

sqlite3 *banco;

void criarTabela() {
  std::string sql = "CREATE TABLE IF NOT EXISTS telemetry ("
                    "id INTEGER PRIMARY KEY AUTOINCREMENT,"
                    "device_id TEXT NOT NULL,"
                    "received_at INTEGER NOT NULL,"
                    "device_timestamp INTEGER,"
                    "temperature REAL,"
                    "humidity REAL,"
                    "battery REAL,"
                    "raw_json TEXT NOT NULL);";

  char *erro;
  int resultado = sqlite3_exec(banco, sql.c_str(), nullptr, nullptr, &erro);
  if (resultado != SQLITE_OK) {
    std::cout << "Erro ao criar tabela: " << erro << std::endl;
  }
}

void salvarNoBanco(std::string device_id, long long recebidoEm,
                   long long timestampDispositivo, double temperatura,
                   double umidade, double bateria, std::string jsonOriginal) {

  std::string sql = "INSERT INTO telemetry "
                    "(device_id, received_at, device_timestamp, temperatura, "
                    "humidity, battery, raw_json) "
                    "VALUES (?, ?, ?, ?, ?, ?, ?);";

  sqlite3_stmt *stmt;
  sqlite3_prepare_v2(banco, sql.c_str(), -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, device_id.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_int64(stmt, 2, recebidoEm);
  sqlite3_bind_int64(stmt, 3, timestampDispositivo);
  sqlite3_bind_double(stmt, 4, temperatura);
  sqlite3_bind_double(stmt, 5, umidade);
  sqlite3_bind_double(stmt, 6, bateria);
  sqlite3_bind_text(stmt, 7, jsonOriginal.c_str(), -1, SQLITE_TRANSIENT);

  if (sqlite3_step(stmt) == SQLITE_DONE) {
    std::cout << "Dado salvo no banco: " << device_id << std::endl;
  } else {
    std::cout << "Erro ao slavar no banco!" << std::endl;
  }

  sqlite3_finalize(stmt);
}

int main() {
  sqlite3_open("telemetry.db", &banco);
  criarTabela();

  mqtt::client cliente(BROKER, CLIENT_ID);

  mqtt::ssl_options opcoesSSL;
  opcoesSSL.set_trust_store(CA_CERT);
  opcoesSSL.set_key_store(CLIENT_CERT);
  opcoesSSL.set_private_key(CLIENT_KEY);
  opcoesSSL.set_enable_server_cert_auth(true);
  mqtt::connect_options opcoesConexao;
  opcoesConexao.set_ssl(opcoesSSL);
  opcoesConexao.set_keep_alive_interval(60);

  std::cout << "Conectano ao broker..." << std::endl;

  cliente.connect(opcoesConexao);
  std::cout << "Conectado" << std::endl;

  cliente.subscribe(TOPICO, 1);
  std::cout << "Assinado no tipico: " << TOPICO << std::endl;

  cliente.start_consuming();

  std::cout << "Aguardando mensgagens..." << std::endl;

  while (true) {
    mqtt::const_message_ptr msg = cliente.consume_message();

    if (!msg)
      continue;

    std::string topico = msg->get_topic();
    std::string payloadTexto = msg->to_string();

    std::cout << "\nMensagem recebida no topico: " << topico << std::endl;
    std::cout << "Conteudo" << payloadTexto << std::endl;

    json dados;

    try {
      dados = json::parse(payloadTexto);
    } catch (...) {
      std::cout << "JSON invalido, ignorando mensagem" << std::endl;
      continue;
    }

    if (!dados.contains("device_id") || !dados.contains("timestamp")) {
      std::cout << "Mensagem sem campos obrigatorios, ignorando." << std::endl;
      continue;
    }

    std::string device_id = dados["device_id"];
    long long timestampDispositivo = dados["timestamp"];
    double temperatura =
        dados.contains("temperatura") ? (double)dados["temperature"] : 0.0;
    double umidade =
        dados.contains("humidity") ? (double)dados["humidity"] : 0.0;
    double bateria = dados.contains("battery") ? (double)dados["battery"] : 0.0;

    long long agora = (long long)std::time(nullptr);

    salvarNoBanco(device_id, agora, timestampDispositivo, temperatura, umidade,
                  bateria, payloadTexto);
  }

  return 0;
}
