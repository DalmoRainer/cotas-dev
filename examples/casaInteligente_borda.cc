#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/csma-module.h"
#include "ns3/applications-module.h"
#include "ns3/inet-socket-address.h"
#include "ns3/ipv4-interface-container.h"

#include "ns3/cotas.h"
#include "ns3/context-provider.h"
#include "ns3/edge-node.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE ("CasaInteligenteBordaExample");

// Função auxiliar para agendar impressões no terminal
void ImprimirMensagem (std::string msg)
{
  std::cout << msg << std::endl;
}

int main (int argc, char *argv[])
{
  CommandLine cmd (__FILE__);
  cmd.Parse (argc, argv);

  std::cout << "========================================================================" << std::endl;
  std::cout << "   COTAS 2: SIMULAÇÃO DE DEBURAÇÃO COM EVENTOS E BORDA POR CÔMODO      " << std::endl;
  std::cout << "========================================================================" << std::endl;

  // 1. Nós da Simulação
  Ptr<Node> centralServerNode = CreateObject<Node> ();

  NodeContainer edgeNodes;
  edgeNodes.Create (2);
  Ptr<Node> edgeSalaNode = edgeNodes.Get (0);
  Ptr<Node> edgeQuartoNode = edgeNodes.Get (1);

  NodeContainer objetosSala;
  objetosSala.Create (2); // Nó 0 = Lâmpada Sala, Nó 1 = Temp Sala

  NodeContainer objetosQuarto;
  objetosQuarto.Create (1); // Presença Quarto

  // 2. Pilha TCP/IP
  InternetStackHelper stack;
  stack.Install (centralServerNode);
  stack.Install (edgeNodes);
  stack.Install (objetosSala);
  stack.Install (objetosQuarto);

  // 3. Conexões de Rede (CSMA)
  CsmaHelper csmaBackbone;
  csmaBackbone.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
  csmaBackbone.SetChannelAttribute ("Delay", TimeValue (MilliSeconds (2)));

  CsmaHelper csmaComodo;
  csmaComodo.SetChannelAttribute ("DataRate", StringValue ("10Mbps"));
  csmaComodo.SetChannelAttribute ("Delay", TimeValue (MilliSeconds (5)));

  NodeContainer backboneNodes;
  backboneNodes.Add (centralServerNode);
  backboneNodes.Add (edgeSalaNode);
  backboneNodes.Add (edgeQuartoNode);
  NetDeviceContainer backboneDevices = csmaBackbone.Install (backboneNodes);

  NodeContainer salaNetworkNodes;
  salaNetworkNodes.Add (edgeSalaNode);
  salaNetworkNodes.Add (objetosSala);
  NetDeviceContainer salaDevices = csmaComodo.Install (salaNetworkNodes);

  NodeContainer quartoNetworkNodes;
  quartoNetworkNodes.Add (edgeQuartoNode);
  quartoNetworkNodes.Add (objetosQuarto);
  NetDeviceContainer quartoDevices = csmaComodo.Install (quartoNetworkNodes);

  // 4. Endereçamento IP
  Ipv4AddressHelper address;

  address.SetBase ("10.1.0.0", "255.255.255.0");
  Ipv4InterfaceContainer backboneInterfaces = address.Assign (backboneDevices);
  Ipv4Address centralServerIp = backboneInterfaces.GetAddress (0); // 10.1.0.1

  address.SetBase ("10.1.1.0", "255.255.255.0");
  Ipv4InterfaceContainer salaInterfaces = address.Assign (salaDevices);
  Ipv4Address edgeSalaLocalIp = salaInterfaces.GetAddress (0); // 10.1.1.1

  address.SetBase ("10.1.2.0", "255.255.255.0");
  Ipv4InterfaceContainer quartoInterfaces = address.Assign (quartoDevices);
  Ipv4Address edgeQuartoLocalIp = quartoInterfaces.GetAddress (0); // 10.1.2.1

  Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

  // 5. Instalar Aplicações
  uint16_t port = 5683;

  // A) Servidor Central CoTaS (Escuta em 10.1.0.1:5683)
  Ptr<CoTaS> cotasApp = CreateObject<CoTaS> ();
  cotasApp->SetAttribute ("Port", UintegerValue (port));
  centralServerNode->AddApplication (cotasApp);
  cotasApp->SetStartTime (Seconds (1.0));
  cotasApp->SetStopTime (Seconds (60.0));

  // B) Nós de Borda (EdgeNodes com Limiar delta = 0.5 e Janela temporal = 300.0s)
  Ptr<EdgeNode> edgeSalaApp = CreateObject<EdgeNode> ();
  edgeSalaApp->Setup (port, centralServerIp, port, 0.5, 300.0);
  edgeSalaNode->AddApplication (edgeSalaApp);
  edgeSalaApp->SetStartTime (Seconds (1.5));
  edgeSalaApp->SetStopTime (Seconds (60.0));

  Ptr<EdgeNode> edgeQuartoApp = CreateObject<EdgeNode> ();
  edgeQuartoApp->Setup (port, centralServerIp, port, 0.5, 300.0);
  edgeQuartoNode->AddApplication (edgeQuartoApp);
  edgeQuartoApp->SetStartTime (Seconds (1.5));
  edgeQuartoApp->SetStopTime (Seconds (60.0));

  // C) OBJETOS INTELIGENTES DA SALA

  // Lâmpada da Sala - Fase 1: DESLIGADA (0.0) de t=5s até t=22s
  Ptr<ContextProvider> lampadaOff = CreateObject<ContextProvider> ();
  lampadaOff->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeSalaLocalIp, port)));
  lampadaOff->SetAttribute ("Interval", TimeValue (Seconds (5.0)));
  lampadaOff->SetAttribute ("ObjectType", UintegerValue (1));
  objetosSala.Get (0)->AddApplication (lampadaOff);
  lampadaOff->SetStartTime (Seconds (5.0));
  lampadaOff->SetStopTime (Seconds (22.0));

  // Lâmpada da Sala - Fase 2: EVENTO! LIGADA (1.0) de t=25s até t=42s
  Ptr<ContextProvider> lampadaOn = CreateObject<ContextProvider> ();
  lampadaOn->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeSalaLocalIp, port)));
  lampadaOn->SetAttribute ("Interval", TimeValue (Seconds (5.0)));
  lampadaOn->SetAttribute ("ObjectType", UintegerValue (2));
  objetosSala.Get (0)->AddApplication (lampadaOn);
  lampadaOn->SetStartTime (Seconds (25.0));
  lampadaOn->SetStopTime (Seconds (42.0));

  // Lâmpada da Sala - Fase 3: EVENTO! DESLIGADA NOVAMENTE (0.0) de t=45s até t=58s
  Ptr<ContextProvider> lampadaOff2 = CreateObject<ContextProvider> ();
  lampadaOff2->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeSalaLocalIp, port)));
  lampadaOff2->SetAttribute ("Interval", TimeValue (Seconds (5.0)));
  lampadaOff2->SetAttribute ("ObjectType", UintegerValue (1));
  objetosSala.Get (0)->AddApplication (lampadaOff2);
  lampadaOff2->SetStartTime (Seconds (45.0));
  lampadaOff2->SetStopTime (Seconds (58.0));

  // Sensor de Temperatura da Sala (Medições a cada 6s)
  Ptr<ContextProvider> tempSala = CreateObject<ContextProvider> ();
  tempSala->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeSalaLocalIp, port)));
  tempSala->SetAttribute ("Interval", TimeValue (Seconds (6.0)));
  tempSala->SetAttribute ("ObjectType", UintegerValue (3));
  objetosSala.Get (1)->AddApplication (tempSala);
  tempSala->SetStartTime (Seconds (3.0));
  tempSala->SetStopTime (Seconds (55.0));

  // D) OBJETOS INTELIGENTES DO QUARTO
  Ptr<ContextProvider> presencaQuarto = CreateObject<ContextProvider> ();
  presencaQuarto->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeQuartoLocalIp, port)));
  presencaQuarto->SetAttribute ("Interval", TimeValue (Seconds (7.0)));
  presencaQuarto->SetAttribute ("ObjectType", UintegerValue (4));
  objetosQuarto.Get (0)->AddApplication (presencaQuarto);
  presencaQuarto->SetStartTime (Seconds (4.0));
  presencaQuarto->SetStopTime (Seconds (55.0));

  // E) Agendamento dos avisos no terminal
  Simulator::Schedule (Seconds (5.0), &ImprimirMensagem, 
                      "\n[t = 5.0s] *** INÍCIO DA SIMULAÇÃO: Lâmpada DESLIGADA (0.0) ***");

  Simulator::Schedule (Seconds (25.0), &ImprimirMensagem, 
                      "\n[t = 25.0s] *** EVENTO: Lâmpada LIGADA (1.0) ***");

  Simulator::Schedule (Seconds (45.0), &ImprimirMensagem, 
                      "\n[t = 45.0s] *** EVENTO: Lâmpada DESLIGADA (0.0) ***");

  // 6. Rodar a Simulação
  Simulator::Stop (Seconds (60.0));
  Simulator::Run ();
  Simulator::Destroy ();

  std::cout << "\n========================================================================" << std::endl;
  std::cout << "   SIMULAÇÃO CONCLUÍDA COM SUCESSO! DEBURAÇÃO FINALIZADA.              " << std::endl;
  std::cout << "========================================================================\n" << std::endl;

  return 0;
}