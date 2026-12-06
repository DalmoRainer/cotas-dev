#ifndef EDGE_NODE_H
#define EDGE_NODE_H

#include "ns3/application.h"
#include "ns3/event-id.h"
#include "ns3/ptr.h"
#include "ns3/ipv4-address.h"
#include "ns3/traced-callback.h"
#include "ns3/socket.h"
#include <map>
#include <string>

namespace ns3 {

class Address;
class Socket;

class EdgeNode : public Application
{
public:
  static TypeId GetTypeId (void);

  EdgeNode ();
  virtual ~EdgeNode ();

  /**
   * \brief Configura os parâmetros do nó de borda
   * \param port Porta de escuta local na Borda
   * \param centralIp IP do servidor central CoTaS
   * \param centralPort Porta do servidor central CoTaS
   * \param deltaThreshold Limiar de variação de dados (ex: 0.5)
   * \param timeThreshold Janela temporal máxima sem envios em segundos (ex: 300.0s)
   */
  void Setup (uint16_t port, Ipv4Address centralIp, uint16_t centralPort, double deltaThreshold = 0.5, double timeThreshold = 300.0);

protected:
  virtual void DoDispose (void);

private:
  virtual void StartApplication (void);
  virtual void StopApplication (void);

  void HandleRead (Ptr<Socket> socket);
  void ForwardToCentral (Ptr<Packet> packet);
  double ExtractValueFromPayload (Ptr<Packet> packet, std::string &objectId);

  uint16_t m_port;              //!< Porta de escuta local
  Ipv4Address m_centralIp;      //!< IP do servidor central CoTaS
  uint16_t m_centralPort;       //!< Porta do servidor central CoTaS
  double m_deltaThreshold;      //!< Limiar de variação (Delta)
  double m_timeThreshold;       //!< Janela temporal limite (segundos)

  Ptr<Socket> m_localSocket;    //!< Socket UDP de escuta
  Ptr<Socket> m_centralSocket;  //!< Socket UDP para encaminhamento

  // Tabelas de estado guardadas na Borda (chave: ID do Objeto)
  std::map<std::string, double> m_lastValues; //!< Último valor efetivamente ENVIADO à central
  std::map<std::string, double> m_lastTimes;  //!< Carimbo de data/hora do último envio (em segundos)
};

} // namespace ns3

#endif /* EDGE_NODE_H */