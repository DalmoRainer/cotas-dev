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

NS_LOG_COMPONENT_DEFINE ("CasaInteligenteBorda02Example");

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
  std::cout << "   COTAS 2: SIMULAÇÃO EXPANDIDA DE BORDA POR CÔMODO (7 CÔMODOS)         " << std::endl;
  std::cout << "========================================================================" << std::endl;

  // 1. Criar Nó Central (CoTaS Central)
  Ptr<Node> centralServerNode = CreateObject<Node> ();

  // 2. Criar 7 Nós de Borda (um para cada cômodo da casa)
  // Índice: 0=Sala, 1=Quarto, 2=Banheiro, 3=Cozinha, 4=Corredor, 5=Dispensa, 6=Garagem
  NodeContainer edgeNodes;
  edgeNodes.Create (7);
  Ptr<Node> edgeSalaNode     = edgeNodes.Get (0);
  Ptr<Node> edgeQuartoNode   = edgeNodes.Get (1);
  Ptr<Node> edgeBanheiroNode = edgeNodes.Get (2);
  Ptr<Node> edgeCozinhaNode  = edgeNodes.Get (3);
  Ptr<Node> edgeCorredorNode = edgeNodes.Get (4);
  Ptr<Node> edgeDispensaNode = edgeNodes.Get (5);
  Ptr<Node> edgeGaragemNode  = edgeNodes.Get (6);

  // 3. Criar Objetos Inteligentes (2 objetos por cômodo = 14 objetos)
  NodeContainer objetosSala;     objetosSala.Create (2);     // 0=Lâmpada Sala, 1=Ar-Condicionado Sala
  NodeContainer objetosQuarto;   objetosQuarto.Create (2);   // 0=Guarda-Roupa, 1=Presença Quarto
  NodeContainer objetosBanheiro; objetosBanheiro.Create (2); // 0=Chuveiro, 1=Espelho Inteligente
  NodeContainer objetosCozinha;  objetosCozinha.Create (2);  // 0=Geladeira, 1=Cafeteira
  NodeContainer objetosCorredor; objetosCorredor.Create (2); // 0=Sensor de Fumaça, 1=Lâmpada Corredor
  NodeContainer objetosDispensa; objetosDispensa.Create (2); // 0=Armário Inventário, 1=Ar-Condicionado Dispensa
  NodeContainer objetosGaragem;  objetosGaragem.Create (2);  // 0=Porta/Portão, 1=Carro Inteligente

  // 4. Instalar Pilha TCP/IP em Todos os Nós
  InternetStackHelper stack;
  stack.Install (centralServerNode);
  stack.Install (edgeNodes);
  stack.Install (objetosSala);
  stack.Install (objetosQuarto);
  stack.Install (objetosBanheiro);
  stack.Install (objetosCozinha);
  stack.Install (objetosCorredor);
  stack.Install (objetosDispensa);
  stack.Install (objetosGaragem);

  // 5. Conexões de Rede (CSMA)
  // Backbone (Backbone principal ligando o Servidor Central às 7 Bordas)
  CsmaHelper csmaBackbone;
  csmaBackbone.SetChannelAttribute ("DataRate", StringValue ("100Mbps"));
  csmaBackbone.SetChannelAttribute ("Delay", TimeValue (MilliSeconds (2)));

  // Sub-redes dos Cômodos (Conecta os objetos à Borda do seu respectivo cômodo)
  CsmaHelper csmaComodo;
  csmaComodo.SetChannelAttribute ("DataRate", StringValue ("10Mbps"));
  csmaComodo.SetChannelAttribute ("Delay", TimeValue (MilliSeconds (5)));

  NodeContainer backboneNodes;
  backboneNodes.Add (centralServerNode);
  backboneNodes.Add (edgeNodes);
  NetDeviceContainer backboneDevices = csmaBackbone.Install (backboneNodes);

  // Redes locais de cada cômodo
  NodeContainer salaNet;     salaNet.Add (edgeSalaNode);     salaNet.Add (objetosSala);
  NodeContainer quartoNet;   quartoNet.Add (edgeQuartoNode);   quartoNet.Add (objetosQuarto);
  NodeContainer banheiroNet; banheiroNet.Add (edgeBanheiroNode); banheiroNet.Add (objetosBanheiro);
  NodeContainer cozinhaNet;  cozinhaNet.Add (edgeCozinhaNode);  cozinhaNet.Add (objetosCozinha);
  NodeContainer corredorNet; corredorNet.Add (edgeCorredorNode); corredorNet.Add (objetosCorredor);
  NodeContainer dispensaNet; dispensaNet.Add (edgeDispensaNode); dispensaNet.Add (objetosDispensa);
  NodeContainer garagemNet;  garagemNet.Add (edgeGaragemNode);  garagemNet.Add (objetosGaragem);

  NetDeviceContainer salaDevices     = csmaComodo.Install (salaNet);
  NetDeviceContainer quartoDevices   = csmaComodo.Install (quartoNet);
  NetDeviceContainer banheiroDevices = csmaComodo.Install (banheiroNet);
  NetDeviceContainer cozinhaDevices  = csmaComodo.Install (cozinhaNet);
  NetDeviceContainer corredorDevices = csmaComodo.Install (corredorNet);
  NetDeviceContainer dispensaDevices = csmaComodo.Install (dispensaNet);
  NetDeviceContainer garagemDevices  = csmaComodo.Install (garagemNet);

  // 6. Endereçamento IP
  Ipv4AddressHelper address;

  // Backbone: 10.1.0.0/24 (Central = 10.1.0.1)
  address.SetBase ("10.1.0.0", "255.255.255.0");
  Ipv4InterfaceContainer backboneInterfaces = address.Assign (backboneDevices);
  Ipv4Address centralServerIp = backboneInterfaces.GetAddress (0); // 10.1.0.1

  // Cômodos (Borda é sempre .1 em sua sub-rede)
  address.SetBase ("10.1.1.0", "255.255.255.0");
  Ipv4InterfaceContainer salaInterfaces = address.Assign (salaDevices);
  Ipv4Address edgeSalaIp = salaInterfaces.GetAddress (0); // 10.1.1.1

  address.SetBase ("10.1.2.0", "255.255.255.0");
  Ipv4InterfaceContainer quartoInterfaces = address.Assign (quartoDevices);
  Ipv4Address edgeQuartoIp = quartoInterfaces.GetAddress (0); // 10.1.2.1

  address.SetBase ("10.1.3.0", "255.255.255.0");
  Ipv4InterfaceContainer banheiroInterfaces = address.Assign (banheiroDevices);
  Ipv4Address edgeBanheiroIp = banheiroInterfaces.GetAddress (0); // 10.1.3.1

  address.SetBase ("10.1.4.0", "255.255.255.0");
  Ipv4InterfaceContainer cozinhaInterfaces = address.Assign (cozinhaDevices);
  Ipv4Address edgeCozinhaIp = cozinhaInterfaces.GetAddress (0); // 10.1.4.1

  address.SetBase ("10.1.5.0", "255.255.255.0");
  Ipv4InterfaceContainer corredorInterfaces = address.Assign (corredorDevices);
  Ipv4Address edgeCorredorIp = corredorInterfaces.GetAddress (0); // 10.1.5.1

  address.SetBase ("10.1.6.0", "255.255.255.0");
  Ipv4InterfaceContainer dispensaInterfaces = address.Assign (dispensaDevices);
  Ipv4Address edgeDispensaIp = dispensaInterfaces.GetAddress (0); // 10.1.6.1

  address.SetBase ("10.1.7.0", "255.255.255.0");
  Ipv4InterfaceContainer garagemInterfaces = address.Assign (garagemDevices);
  Ipv4Address edgeGaragemIp = garagemInterfaces.GetAddress (0); // 10.1.7.1

  Ipv4GlobalRoutingHelper::PopulateRoutingTables ();

  // 7. Aplicações
  uint16_t port = 5683;

  // A) Servidor Central CoTaS (Escuta em 10.1.0.1:5683)
  Ptr<CoTaS> cotasApp = CreateObject<CoTaS> ();
  cotasApp->SetAttribute ("Port", UintegerValue (port));
  centralServerNode->AddApplication (cotasApp);
  cotasApp->SetStartTime (Seconds (1.0));
  cotasApp->SetStopTime (Seconds (60.0));

  // B) Aplicação EdgeNode instalada nas 7 Bordas
  double deltaThreshold = 0.5;
  double timeThreshold  = 300.0;

  for (uint32_t i = 0; i < 7; ++i)
    {
      Ptr<EdgeNode> edgeApp = CreateObject<EdgeNode> ();
      edgeApp->Setup (port, centralServerIp, port, deltaThreshold, timeThreshold);
      edgeNodes.Get (i)->AddApplication (edgeApp);
      edgeApp->SetStartTime (Seconds (1.5));
      edgeApp->SetStopTime (Seconds (60.0));
    }

  // C) OBJETOS INTELIGENTES POR CÔMODO

  // --- 1. SALA ---
  // Objeto 0: Lâmpada da Sala (Contexto Dinâmico - Estado de luz altera t=25s e t=45s)
  Ptr<ContextProvider> lampadaSalaOff = CreateObject<ContextProvider> ();
  lampadaSalaOff->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeSalaIp, port)));
  lampadaSalaOff->SetAttribute ("Interval", TimeValue (Seconds (5.0)));
  lampadaSalaOff->SetAttribute ("ObjectType", UintegerValue (1)); // Off
  objetosSala.Get (0)->AddApplication (lampadaSalaOff);
  lampadaSalaOff->SetStartTime (Seconds (5.0));
  lampadaSalaOff->SetStopTime (Seconds (22.0));

  Ptr<ContextProvider> lampadaSalaOn = CreateObject<ContextProvider> ();
  lampadaSalaOn->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeSalaIp, port)));
  lampadaSalaOn->SetAttribute ("Interval", TimeValue (Seconds (5.0)));
  lampadaSalaOn->SetAttribute ("ObjectType", UintegerValue (2)); // On (Evento!)
  objetosSala.Get (0)->AddApplication (lampadaSalaOn);
  lampadaSalaOn->SetStartTime (Seconds (25.0));
  lampadaSalaOn->SetStopTime (Seconds (42.0));

  Ptr<ContextProvider> lampadaSalaOff2 = CreateObject<ContextProvider> ();
  lampadaSalaOff2->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeSalaIp, port)));
  lampadaSalaOff2->SetAttribute ("Interval", TimeValue (Seconds (5.0)));
  lampadaSalaOff2->SetAttribute ("ObjectType", UintegerValue (1)); // Off (Evento!)
  objetosSala.Get (0)->AddApplication (lampadaSalaOff2);
  lampadaSalaOff2->SetStartTime (Seconds (45.0));
  lampadaSalaOff2->SetStopTime (Seconds (58.0));

  // Objeto 1: Ar-Condicionado Sala (ObjectType 8 - Contexto Dinâmico)
  Ptr<ContextProvider> acSala = CreateObject<ContextProvider> ();
  acSala->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeSalaIp, port)));
  acSala->SetAttribute ("Interval", TimeValue (Seconds (6.0)));
  acSala->SetAttribute ("ObjectType", UintegerValue (8));
  objetosSala.Get (1)->AddApplication (acSala);
  acSala->SetStartTime (Seconds (4.0));
  acSala->SetStopTime (Seconds (58.0));

  // --- 2. QUARTO ---
  // Objeto 0: Guarda-Roupa (ObjectType 5 - Contexto Estático)
  Ptr<ContextProvider> guardaRoupa = CreateObject<ContextProvider> ();
  guardaRoupa->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeQuartoIp, port)));
  guardaRoupa->SetAttribute ("Interval", TimeValue (Seconds (10.0)));
  guardaRoupa->SetAttribute ("ObjectType", UintegerValue (5));
  objetosQuarto.Get (0)->AddApplication (guardaRoupa);
  guardaRoupa->SetStartTime (Seconds (3.0));
  guardaRoupa->SetStopTime (Seconds (58.0));

  // Objeto 1: Câmera/Presença Quarto (ObjectType 4 - Contexto Dinâmico altera em t=35s)
  Ptr<ContextProvider> presencaQuartoSem = CreateObject<ContextProvider> ();
  presencaQuartoSem->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeQuartoIp, port)));
  presencaQuartoSem->SetAttribute ("Interval", TimeValue (Seconds (7.0)));
  presencaQuartoSem->SetAttribute ("ObjectType", UintegerValue (1)); // Sem presença
  objetosQuarto.Get (1)->AddApplication (presencaQuartoSem);
  presencaQuartoSem->SetStartTime (Seconds (4.0));
  presencaQuartoSem->SetStopTime (Seconds (32.0));

  Ptr<ContextProvider> presencaQuartoCom = CreateObject<ContextProvider> ();
  presencaQuartoCom->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeQuartoIp, port)));
  presencaQuartoCom->SetAttribute ("Interval", TimeValue (Seconds (7.0)));
  presencaQuartoCom->SetAttribute ("ObjectType", UintegerValue (2)); // Presença detectada! (Evento!)
  objetosQuarto.Get (1)->AddApplication (presencaQuartoCom);
  presencaQuartoCom->SetStartTime (Seconds (35.0));
  presencaQuartoCom->SetStopTime (Seconds (58.0));

  // --- 3. BANHEIRO ---
  // Objeto 0: Chuveiro Inteligente (ObjectType 11 - Contexto Dinâmico)
  Ptr<ContextProvider> chuveiro = CreateObject<ContextProvider> ();
  chuveiro->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeBanheiroIp, port)));
  chuveiro->SetAttribute ("Interval", TimeValue (Seconds (8.0)));
  chuveiro->SetAttribute ("ObjectType", UintegerValue (11));
  objetosBanheiro.Get (0)->AddApplication (chuveiro);
  chuveiro->SetStartTime (Seconds (5.0));
  chuveiro->SetStopTime (Seconds (58.0));

  // Objeto 1: Espelho Inteligente (ObjectType 1 - Contexto Estático)
  Ptr<ContextProvider> espelho = CreateObject<ContextProvider> ();
  espelho->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeBanheiroIp, port)));
  espelho->SetAttribute ("Interval", TimeValue (Seconds (10.0)));
  espelho->SetAttribute ("ObjectType", UintegerValue (1));
  objetosBanheiro.Get (1)->AddApplication (espelho);
  espelho->SetStartTime (Seconds (6.0));
  espelho->SetStopTime (Seconds (58.0));

  // --- 4. COZINHA ---
  // Objeto 0: Geladeira Inteligente (ObjectType 18 - Contexto Dinâmico altera em t=30s)
  Ptr<ContextProvider> geladeiraFechada = CreateObject<ContextProvider> ();
  geladeiraFechada->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeCozinhaIp, port)));
  geladeiraFechada->SetAttribute ("Interval", TimeValue (Seconds (5.0)));
  geladeiraFechada->SetAttribute ("ObjectType", UintegerValue (1)); // Normal
  objetosCozinha.Get (0)->AddApplication (geladeiraFechada);
  geladeiraFechada->SetStartTime (Seconds (3.0));
  geladeiraFechada->SetStopTime (Seconds (28.0));

  Ptr<ContextProvider> geladeiraAberta = CreateObject<ContextProvider> ();
  geladeiraAberta->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeCozinhaIp, port)));
  geladeiraAberta->SetAttribute ("Interval", TimeValue (Seconds (5.0)));
  geladeiraAberta->SetAttribute ("ObjectType", UintegerValue (2)); // Porta aberta / Temp sobe (Evento!)
  objetosCozinha.Get (0)->AddApplication (geladeiraAberta);
  geladeiraAberta->SetStartTime (Seconds (30.0));
  geladeiraAberta->SetStopTime (Seconds (58.0));

  // Objeto 1: Cafeteira Inteligente (ObjectType 10 - Contexto Dinâmico)
  Ptr<ContextProvider> cafeteira = CreateObject<ContextProvider> ();
  cafeteira->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeCozinhaIp, port)));
  cafeteira->SetAttribute ("Interval", TimeValue (Seconds (9.0)));
  cafeteira->SetAttribute ("ObjectType", UintegerValue (10));
  objetosCozinha.Get (1)->AddApplication (cafeteira);
  cafeteira->SetStartTime (Seconds (4.0));
  cafeteira->SetStopTime (Seconds (58.0));

  // --- 5. CORREDOR ---
  // Objeto 0: Sensor de Fumaça (ObjectType 30 - Contexto Dinâmico)
  Ptr<ContextProvider> sensorFumaca = CreateObject<ContextProvider> ();
  sensorFumaca->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeCorredorIp, port)));
  sensorFumaca->SetAttribute ("Interval", TimeValue (Seconds (8.0)));
  sensorFumaca->SetAttribute ("ObjectType", UintegerValue (30));
  objetosCorredor.Get (0)->AddApplication (sensorFumaca);
  sensorFumaca->SetStartTime (Seconds (5.0));
  sensorFumaca->SetStopTime (Seconds (58.0));

  // Objeto 1: Lâmpada Corredor (ObjectType 21 - Contexto Dinâmico)
  Ptr<ContextProvider> lampadaCorredor = CreateObject<ContextProvider> ();
  lampadaCorredor->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeCorredorIp, port)));
  lampadaCorredor->SetAttribute ("Interval", TimeValue (Seconds (6.0)));
  lampadaCorredor->SetAttribute ("ObjectType", UintegerValue (21));
  objetosCorredor.Get (1)->AddApplication (lampadaCorredor);
  lampadaCorredor->SetStartTime (Seconds (4.0));
  lampadaCorredor->SetStopTime (Seconds (58.0));

  // --- 6. DISPENSA ---
  // Objeto 0: Armário Inventário (ObjectType 6 - Contexto Estático)
  Ptr<ContextProvider> armarioDispensa = CreateObject<ContextProvider> ();
  armarioDispensa->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeDispensaIp, port)));
  armarioDispensa->SetAttribute ("Interval", TimeValue (Seconds (10.0)));
  armarioDispensa->SetAttribute ("ObjectType", UintegerValue (6));
  objetosDispensa.Get (0)->AddApplication (armarioDispensa);
  armarioDispensa->SetStartTime (Seconds (5.0));
  armarioDispensa->SetStopTime (Seconds (58.0));

  // Objeto 1: Ar-Condicionado Dispensa (ObjectType 8 - Contexto Dinâmico)
  Ptr<ContextProvider> acDispensa = CreateObject<ContextProvider> ();
  acDispensa->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeDispensaIp, port)));
  acDispensa->SetAttribute ("Interval", TimeValue (Seconds (7.0)));
  acDispensa->SetAttribute ("ObjectType", UintegerValue (8));
  objetosDispensa.Get (1)->AddApplication (acDispensa);
  acDispensa->SetStartTime (Seconds (6.0));
  acDispensa->SetStopTime (Seconds (58.0));

  // --- 7. GARAGEM ---
  // Objeto 0: Porta/Portão Garagem (ObjectType 26 - Contexto Dinâmico)
  Ptr<ContextProvider> portaGaragem = CreateObject<ContextProvider> ();
  portaGaragem->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeGaragemIp, port)));
  portaGaragem->SetAttribute ("Interval", TimeValue (Seconds (8.0)));
  portaGaragem->SetAttribute ("ObjectType", UintegerValue (26));
  objetosGaragem.Get (0)->AddApplication (portaGaragem);
  portaGaragem->SetStartTime (Seconds (4.0));
  portaGaragem->SetStopTime (Seconds (58.0));

  // Objeto 1: Carro Inteligente (ObjectType 12 - Contexto Estático/Metadados)
  Ptr<ContextProvider> carroInteligente = CreateObject<ContextProvider> ();
  carroInteligente->SetAttribute ("Remote", AddressValue (InetSocketAddress (edgeGaragemIp, port)));
  carroInteligente->SetAttribute ("Interval", TimeValue (Seconds (9.0)));
  carroInteligente->SetAttribute ("ObjectType", UintegerValue (12));
  objetosGaragem.Get (1)->AddApplication (carroInteligente);
  carroInteligente->SetStartTime (Seconds (5.0));
  carroInteligente->SetStopTime (Seconds (58.0));

  // D) Impressões Agendadas no Terminal
  Simulator::Schedule (Seconds (5.0), &ImprimirMensagem, 
                      "\n[t = 5.0s] *** INÍCIO DA SIMULAÇÃO: 7 Bordas Ativas | Lâmpada Sala DESLIGADA | Geladeira NORMAL ***");

  Simulator::Schedule (Seconds (25.0), &ImprimirMensagem, 
                      "\n[t = 25.0s] *** EVENTO DINÂMICO 1: Lâmpada da Sala foi LIGADA! (Estado -> 1.0) ***");

  Simulator::Schedule (Seconds (30.0), &ImprimirMensagem, 
                      "\n[t = 30.0s] *** EVENTO DINÂMICO 2: Geladeira da Cozinha ABERTA! (Mudança de temperatura) ***");

  Simulator::Schedule (Seconds (35.0), &ImprimirMensagem, 
                      "\n[t = 35.0s] *** EVENTO DINÂMICO 3: Presença Detectada no Quarto! (Angelo entrou no cômodo) ***");

  Simulator::Schedule (Seconds (45.0), &ImprimirMensagem, 
                      "\n[t = 45.0s] *** EVENTO DINÂMICO 4: Lâmpada da Sala foi DESLIGADA! (Estado -> 0.0) ***");

  // 8. Executar Simulação
  Simulator::Stop (Seconds (60.0));
  Simulator::Run ();
  Simulator::Destroy ();

  std::cout << "\n========================================================================" << std::endl;
  std::cout << "   SIMULAÇÃO casaInteligente_borda02 CONCLUÍDA COM SUCESSO!            " << std::endl;
  std::cout << "========================================================================\n" << std::endl;

  return 0;
}