#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/edge-node.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <sstream>

namespace ns3 {

NS_LOG_COMPONENT_DEFINE ("EdgeNodeApplication");

NS_OBJECT_ENSURE_REGISTERED (EdgeNode);

TypeId
EdgeNode::GetTypeId (void)
{
  static TypeId tid = TypeId ("ns3::EdgeNode")
    .SetParent<Application> ()
    .SetGroupName ("Applications")
    .AddConstructor<EdgeNode> ()
    .AddAttribute ("Port", "Porta local de escuta",
                   UintegerValue (5683),
                   MakeUintegerAccessor (&EdgeNode::m_port),
                   MakeUintegerChecker<uint16_t> ())
    .AddAttribute ("DeltaThreshold", "Limiar de variação para envio",
                   DoubleValue (0.5),
                   MakeDoubleAccessor (&EdgeNode::m_deltaThreshold),
                   MakeDoubleChecker<double> ())
    .AddAttribute ("TimeThreshold", "Tempo máximo em segundos sem envios (Heartbeat)",
                   DoubleValue (300.0),
                   MakeDoubleAccessor (&EdgeNode::m_timeThreshold),
                   MakeDoubleChecker<double> ())
    ;
  return tid;
}

EdgeNode::EdgeNode ()
  : m_port (5683),
    m_centralIp ("10.1.0.1"),
    m_centralPort (5683),
    m_deltaThreshold (0.5),
    m_timeThreshold (300.0),
    m_localSocket (nullptr),
    m_centralSocket (nullptr)
{
}

EdgeNode::~EdgeNode ()
{
  m_localSocket = nullptr;
  m_centralSocket = nullptr;
}

void
EdgeNode::Setup (uint16_t port, Ipv4Address centralIp, uint16_t centralPort, double deltaThreshold, double timeThreshold)
{
  m_port = port;
  m_centralIp = centralIp;
  m_centralPort = centralPort;
  m_deltaThreshold = deltaThreshold;
  m_timeThreshold = timeThreshold;
}

void
EdgeNode::DoDispose (void)
{
  m_localSocket = nullptr;
  m_centralSocket = nullptr;
  Application::DoDispose ();
}

void
EdgeNode::StartApplication (void)
{
  std::cout << "----------------------------------------------------------------------" << std::endl;
  std::cout << "[BORDA] Aplicação EdgeNode iniciada na porta " << m_port 
            << " | Servidor Central: " << m_centralIp << ":" << m_centralPort
            << " | Limiar Delta = " << m_deltaThreshold 
            << " | Janela Limite = " << m_timeThreshold << "s" << std::endl;
  std::cout << "----------------------------------------------------------------------" << std::endl;

  if (m_localSocket == nullptr)
    {
      TypeId tid = TypeId::LookupByName ("ns3::UdpSocketFactory");
      m_localSocket = Socket::CreateSocket (GetNode (), tid);
      InetSocketAddress local = InetSocketAddress (Ipv4Address::GetAny (), m_port);
      if (m_localSocket->Bind (local) == -1)
        {
          NS_FATAL_ERROR ("EdgeNode: Falha ao fazer bind do socket local!");
        }
    }

  if (m_centralSocket == nullptr)
    {
      TypeId tid = TypeId::LookupByName ("ns3::UdpSocketFactory");
      m_centralSocket = Socket::CreateSocket (GetNode (), tid);
      m_centralSocket->Connect (InetSocketAddress (m_centralIp, m_centralPort));
    }

  m_localSocket->SetRecvCallback (MakeCallback (&EdgeNode::HandleRead, this));
}

void
EdgeNode::StopApplication (void)
{
  if (m_localSocket != nullptr)
    {
      m_localSocket->Close ();
      m_localSocket->SetRecvCallback (MakeNullCallback<void, Ptr<Socket>> ());
    }
  if (m_centralSocket != nullptr)
    {
      m_centralSocket->Close ();
    }
  std::cout << "[BORDA] Aplicação EdgeNode finalizada." << std::endl;
}

double
EdgeNode::ExtractValueFromPayload (Ptr<Packet> packet, std::string &objectId)
{
  uint32_t size = packet->GetSize ();
  if (size == 0)
    {
      objectId = "desconhecido";
      return 0.0;
    }

  std::vector<uint8_t> buffer (size);
  packet->CopyData (buffer.data (), size);

  std::string rawStr (reinterpret_cast<char*> (buffer.data ()), size);

  // Procura o delimitador de payload CoAP (0xFF = 255) se existir
  std::string payload = rawStr;
  size_t payloadMarker = rawStr.find (static_cast<char> (0xFF));
  if (payloadMarker != std::string::npos && payloadMarker + 1 < rawStr.size ())
    {
      payload = rawStr.substr (payloadMarker + 1);
    }

  // Tenta extrair o ID do objeto
  objectId = "objeto_desconhecido";
  size_t idPos = payload.find ("\"id\"");
  if (idPos != std::string::npos)
    {
      size_t startQuote = payload.find ("\"", idPos + 4);
      size_t endQuote = payload.find ("\"", startQuote + 1);
      if (startQuote != std::string::npos && endQuote != std::string::npos)
        {
          objectId = payload.substr (startQuote + 1, endQuote - startQuote - 1);
        }
    }

  double value = 0.0;
  bool foundValue = false;

  // 1. Procura por "value": X
  size_t valPos = payload.find ("\"value\"");
  if (valPos != std::string::npos)
    {
      size_t colonPos = payload.find (":", valPos);
      if (colonPos != std::string::npos)
        {
          size_t startNum = payload.find_first_of ("0123456789.-", colonPos + 1);
          if (startNum != std::string::npos)
            {
              try
                {
                  value = std::stod (payload.substr (startNum));
                  foundValue = true;
                }
              catch (...) {}
            }
        }
    }

  // 2. Se não encontrou "value", procura por "ObjectType" ou tenta mapear números no payload
  if (!foundValue)
    {
      size_t typePos = payload.find ("\"objectType\"");
      if (typePos == std::string::npos)
        typePos = payload.find ("\"type\"");

      if (typePos != std::string::npos)
        {
          size_t colonPos = payload.find (":", typePos);
          if (colonPos != std::string::npos)
            {
              size_t startNum = payload.find_first_of ("0123456789", colonPos + 1);
              if (startNum != std::string::npos)
                {
                  try
                    {
                      int typeVal = std::stoi (payload.substr (startNum));
                      // Convenção de exemplo para teste: 
                      // tipo 1 = Lampada Off (0.0), tipo 2 = Lampada On (1.0)
                      if (typeVal == 1) value = 0.0;
                      else if (typeVal == 2) value = 1.0;
                      else value = static_cast<double> (typeVal);
                      foundValue = true;
                    }
                  catch (...) {}
                }
            }
        }
    }

  // 3. Fallback: Se ainda não encontrou, busca qualquer valor numérico no payload
  if (!foundValue)
    {
      size_t numPos = payload.find_first_of ("0123456789");
      if (numPos != std::string::npos)
        {
          try
            {
              value = std::stod (payload.substr (numPos));
            }
          catch (...)
            {
              value = 0.0;
            }
        }
    }

  return value;
}

void
EdgeNode::HandleRead (Ptr<Socket> socket)
{
  Ptr<Packet> packet;
  Address from;
  while ((packet = socket->RecvFrom (from)))
    {
      InetSocketAddress inetFrom = InetSocketAddress::ConvertFrom (from);
      Ipv4Address senderIp = inetFrom.GetIpv4 ();

      std::string objectId;
      double newValue = ExtractValueFromPayload (packet, objectId);

      if (objectId == "objeto_desconhecido")
        {
          std::ostringstream oss;
          oss << senderIp;
          objectId = "Sensor_" + oss.str ();
        }

      double currentTimeSec = Simulator::Now ().GetSeconds ();

      bool isFirstTime = (m_lastValues.find (objectId) == m_lastValues.end ());
      double lastVal = isFirstTime ? 0.0 : m_lastValues[objectId];
      double lastTimeSec = isFirstTime ? 0.0 : m_lastTimes[objectId];

      double delta = std::abs (newValue - lastVal);
      double timeDiff = currentTimeSec - lastTimeSec;

      bool shouldSend = false;
      std::string reason = "";

      if (isFirstTime)
        {
          shouldSend = true;
          reason = "Primeiro registro do objeto";
        }
      else if (delta >= m_deltaThreshold)
        {
          shouldSend = true;
          reason = "Mudança significativa (Delta = " + std::to_string (delta) + " >= " + std::to_string (m_deltaThreshold) + ")";
        }
      else if (timeDiff >= m_timeThreshold)
        {
          shouldSend = true;
          reason = "Janela temporal atingida (" + std::to_string (timeDiff) + "s >= " + std::to_string (m_timeThreshold) + "s)";
        }
      else
        {
          shouldSend = false;
          reason = "Sem variação relevante (Delta = " + std::to_string (delta) + " < " + std::to_string (m_deltaThreshold) + ")";
        }

      std::cout << std::fixed << std::setprecision (1);
      std::cout << "[t = " << currentTimeSec << "s] BORDA (" << GetNode ()->GetId () << ") recebeu de " 
                << objectId << " [valor extraído: " << newValue << "]: ";

      if (shouldSend)
        {
          std::cout << "*** ENCAMINHANDO AO COTAS CENTRAL *** (" << reason << ")" << std::endl;
          
          m_lastValues[objectId] = newValue;
          m_lastTimes[objectId] = currentTimeSec;

          ForwardToCentral (packet);
        }
      else
        {
          std::cout << "[DESCARTADO LOCALMENTE PELA BORDA] (" << reason << ")" << std::endl;
        }
    }
}

void
EdgeNode::ForwardToCentral (Ptr<Packet> packet)
{
  if (m_centralSocket != nullptr)
    {
      m_centralSocket->Send (packet->Copy ());
    }
}

} // namespace ns3