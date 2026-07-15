
# 1 firmware ESP32

A biblioteca [paho](www.eclipse.dev/paho/) foi utilizado para a criação de um cliente que ser connectar ao mosquitto na porta na porta 8883 usando TLS.

## Como gerar os certificados

Para implementação com mTSL (mutual TSL) é necessarios criar chaves privadas para a CA, servidor e cliente.

1. Criar a chave privada da CA (autoridade certificadora) que será usada para assinar os certificados do servido e cliente. O comando abaixo cria uma chave RSA com tamanho de 4096, em seguida um certificado autoassinado da chave é criado.  

openssl genrsa -out ca.key 4096

openssl req -x509 -new -nodes -key ca.key -sha256 -days 3650 -out ca.crt -subj "/C=BR/ST=RS/O=DesafioBolsa/CN=DesafioBolsa-CA"

- req: cria um certificado autossinado com a chave ca.key.
- new: cria um novo certificado, evitando assim que openssl use dados existentes.
- nodes: Opção que dessabilita a senha da chave.
- key: qual chave será usada.
- sha256: algoritmo hash utilizado.
- days: valdiade do certificado.
- out: nome do arquivo que será usado no certificado.
- subj: Preenchimento automatico dos campos C(Country), ST(State), O(Organization), CN(common name),

1. Gerar um chave para o servidor.

Comando para cria a chave RSA:
  openssl genrsa -out server.key 4096

Requisição de certificado (CSR):
  openssl req -new -key server.key -out server.csr -subj "/C=BR/ST=RS/O=DesafioBolsa/CN=localhost

Assinar o CSR usando a CA:
  openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial -out server.crt -days 825 -sha256

- in: arquivo de entrada.
- CA: certificado que será usado.
- CAkey: chave privada do CA.
- CAcreateserial: número de série.
- out: arquivo de saída.

Os comandos acima será usado para criar a chave do cliente usando a chave do cliente.

# Como subir o broker

Primeiro será necessarios atualziar a localição dos certificados no arquivo mosquitto.conf com as localização dos seguintes arquivos:

- cafile: certificado autoassinado autoassinado ou da certificadorar.
- certfile: certificado do servidor.
- keyfile: chave privada do servidor.
- listener: Porta.

Comando para compilar o arquivo:
g++ client.cpp -o firmware_sim -lpaho-mqttpp3 -lpaho-mqtt3as -std=c++17
