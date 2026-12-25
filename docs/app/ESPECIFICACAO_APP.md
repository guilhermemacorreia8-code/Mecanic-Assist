# Zelo — especificação do app (v0, 25/12/2026)

Nome **provisório**: **Zelo** (decidir depois se fica "Zelo", "Zelo Auto" etc.; falta checar INPI e domínio).
Protótipo visual aprovado como ponto de partida: claude.ai/artifact/Mq5Pzwy1nYuWpumCkF6Kiz (privado do usuário).
Simulação do painel em tamanho real: claude.ai/artifact/EQnRMsPXLBYbAWxdrLZYkF.

Tudo aqui é proposta para aprovar por partes. O que depende do carro real (PIDs, faixas, formato do resumo) é **suposição** até o teste no carro.

---

## 1. Público e tom

- Quem tem um carro bom e quer acompanhar o estado dele no dia a dia, **sem depender de mecânico nem de outra pessoa** — incluindo, e principalmente, quem não entende de carro (o caso das mulheres que dependem do marido/mecânico é central).
- **Não** é para quem tuna carro. Visual escuro, tecnológico e limpo; texto em linguagem do dia a dia, sem jargão no perfil Simples, nunca condescendente.

## 2. Plataforma

- **App Android empacotado como APK**, baixado do site (sem loja), feito com **Capacitor**: o mesmo HTML/CSS/JS puro do app, dentro de um app nativo.
  - Por quê: o Chrome/PWA **para GPS e Bluetooth com a tela apagada**; no APK dá para manter **GPS e BLE em segundo plano** (Android exige uma **notificação fixa** enquanto grava a viagem).
  - Plugins nativos previstos: BLE (no lugar do Web Bluetooth), geolocalização em segundo plano, notificações locais, armazenamento local.
- **Custos do APK por fora da loja** (a resolver no beta):
  - Instalar exige liberar "apps de fontes desconhecidas" e o Android/Play Protect mostra alertas → **tutorial com imagens no site**; para o público leigo isso é atrito real. Reavaliar Play Store se atrapalhar as vendas.
  - **Atualização não é automática** como no PWA → o app verifica versão no servidor e oferece baixar; conteúdo web pode vir do servidor (cuidado com segurança).
- iPhone fora por ora (ver CLAUDE.md §0).

## 3. Navegação

Barra inferior com 5 abas: **Início · Viagens · Manutenção · Mecânico · Meu carro**. Avisos importantes também chegam como **notificação**.

## 4. Telas

### 4.1 Início — revisada e aprovada em 25/12/2026
- **Quatro estados** (o código decide, não a IA), no selo e na frase do topo:
  | Estado | Quando | Simples | Completo |
  |---|---|---|---|
  | Tudo certo (verde) | Nada pendente | "Seu carro está bem" | "Sistema em ordem · 0 códigos de falha" |
  | Lembrete (âmbar) | Manutenção vencendo em até 30 dias ou 1.000 km | "A troca de óleo está chegando" | "1 lembrete · óleo em 350 km" |
  | Atenção (laranja) | Algo fora do normal do carro sem urgência, ou código de falha leve | "Vale levar na oficina nos próximos dias" | Código e leitura |
  | Alerta (vermelho) | Risco ao motor (superaquecimento, luz de injeção piscando) | "Pare assim que puder" | Valor e limite |
- **Pontos padrão no carro:** motor (temperatura), bateria (tensão estimada), combustível (se o carro informar), óleo e pneus (lembretes), câmbio (códigos). Cor = estado do ponto; **o ponto mais urgente já vem selecionado**.
- **Com o carro em movimento, o app não mostra detalhes:** a tela da viagem é o **painel**. O app mostra só "Gravando viagem" e os alertas graves; o Início completo aparece com o carro parado.
- **Vários carros por conta**, com seletor no topo do Início, e **carro compartilhado** entre contas (o dono convida; ex.: Renegade do usuário e Compass da namorada).

- Selo de estado: "1 lembrete", "Tudo certo", "Atenção" (cores: verde/âmbar/vermelho).
- Título em uma frase: Simples ("Seu carro está bem") / Completo ("Sistema em ordem" + contagem de lembretes, códigos de falha, km do dia).
- **Carro em 360°**: o carro **do modelo da pessoa**, sobre uma plataforma iluminada em fundo preto, gira com o dedo (inércia; gira devagar parado). **Pontos** sobre o carro: bateria, motor, óleo, pneus, combustível, câmbio (e outros que o carro informar). Toque no ponto → cartão de detalhe embaixo.
  - Cada carro informa coisas diferentes: o ponto só aparece se houver dado (padrão OBD) ou lembrete (base de veículos). **Pressão dos pneus e "saúde da bateria" não são padrão OBD**: bateria = estimativa pela tensão; pneus = lembrete de rodízio, ou pressão se o modelo tiver comando conhecido.
  - Desenho: no app real, **modelo 3D sólido** (linhas de trás escondidas, iluminação). **Risco de direito sobre o desenho dos carros de marca** (modelos 3D comprados costumam ser "uso editorial") → licenciar, criar contornos próprios estilizados ou começar por **tipo de carroceria** (SUV, sedã, hatch, picape). Confirmar com advogado.
- Cartões rápidos: Simples (km e gasto de hoje) / Completo (líquido do motor, tensão, correção longa, consumo médio).
- Estado da conexão com o painel.

### 4.2 Viagens — revisada e aprovada em 25/12/2026
- **Topo:** resumo da semana/mês (km, gasto aproximado, consumo médio) com seletor Semana | Mês; cartão **"Onde estacionei"** (ponto final da última viagem).
- **Cada viagem:** nome, horário, duração, km, consumo, gasto aproximado; **ícone colorido** quando algo chamou atenção. **Comentário da IA só quando há algo a dizer.**
  - Simples: km, tempo, gasto e uma frase ("Direção econômica"). Completo: + temperatura máxima, correções de mistura, códigos de falha, consumo por trecho.
- **Nome da viagem:** o app detecta **lugares frequentes** e pede para a pessoa nomeá-los (Casa, Trabalho, Academia); os demais aparecem **pelo bairro** (geocodificação reversa — escolher serviço e custo).
- **Detalhe:** mapa do trajeto com trechos coloridos (camada consumo ou temperatura), gráfico no tempo (temperatura, velocidade, consumo) com picos, códigos/alertas e comentário da IA.
- **Gasto:** quando o app percebe que o tanque subiu (nível de combustível, se o carro informar), **pergunta o preço do litro e o combustível**; até lá usa o último valor informado. Sem nível de combustível no carro: registro manual de abastecimento.
- **GPS guardado por 90 dias** por padrão (ajustável; apagar a qualquer momento); resumos e números ficam para sempre.

### 4.3 Manutenção — revisada e aprovada em 25/12/2026
- **Lista por urgência:** vencidos (vermelho) → chegando (âmbar) → em dia. Cada item: barra de prazo (km e tempo, o que vencer primeiro) e o intervalo do manual por escrito. Item sem prazo cadastrado: "Confirmar no manual".
- **Avisos no celular:** 30 dias/1.000 km antes, 7 dias antes, no vencimento e **1×/semana enquanto vencido** (sem insistir mais).
- **Cuidados rápidos** feitos pela própria pessoa, com **passo a passo ilustrado**: nível do líquido de arrefecimento (a cada 7 dias), calibrar pneus (a cada 15 dias, com a pressão do carro vinda da base), conferir nível do óleo.
- **Uso normal × severo:** o app **aplica o cronograma severo sozinho e avisa o porquê** ("70% das viagens têm menos de 6 km"); a pessoa pode voltar ao normal.
- **Marcar como feito:** data e km (automáticos), oficina e valor (opcionais), observação e **foto da nota lida pela IA** (preenche valor, itens e oficina; a pessoa confere; custo de centavos por nota).
- **Histórico** com tudo o que foi feito (ex.: Renegade: válvula termostática e tampa do reservatório) e **total gasto no ano**.
- **Futuro (fora do beta):** "Encontrar oficina" — próximas ou parceiras, possível receita por comissão.

### 4.4 Mecânico (IA) — revisada e aprovada em 25/12/2026
- **Contexto de cada conversa:** carro (modelo, ano, motor, km) + trechos relevantes do manual + histórico (manutenções, viagens recentes, "normal" do carro) + códigos de falha e alertas ativos. **Nunca inventa leitura do carro.**
- **Tom segue o perfil:** Simples (sem jargão) ou Completo (técnico, com códigos e valores). Toda resposta termina com **o que fazer agora** e **quando procurar oficina**.
- **Regras de segurança fixas:** com alerta vermelho ativo, a primeira frase é de segurança; nunca mandar seguir viagem com risco ao motor; nunca orientar mexer em peça quente ou sistema elétrico perigoso.
- **Botão "Explicar"** em códigos de falha e alertas abre a conversa já com o contexto. Conversa salva por carro; não abre com o carro em movimento.
- **Fotos na conversa** (luz do painel, vazamento, peça gasta) para a IA analisar.
- **Uso justo: ~50 perguntas/mês** na assinatura; acima disso o app avisa e libera no mês seguinte.
- **Preço de serviços:** a IA pode dar **faixa aproximada**, sempre marcada como variável por região e oficina.

### 4.5 Meu carro — revisada e aprovada em 25/12/2026
1. **Carro:** modelo, ano, motor, km (atualiza sozinha pelas viagens; corrigível pelo hodômetro). Uma página por carro + "adicionar carro".
2. **Painel:** parear, conexão, brilho, versão do firmware, **perfil do painel** (Simples/Completo, pode diferir do app). **Firmware atualizado pelo app** (celular baixa e envia por Bluetooth), com proteção para nunca travar o painel no meio (duas partições, volta à versão anterior se falhar).
3. **Perfil do app:** Simples ou Completo.
4. **Avisos:** problemas sérios (recomendado sempre ligado), lembretes, resumo de viagem.
5. **Privacidade:** GPS liga/desliga, tempo de guarda (90 dias padrão), exportar meus dados, apagar tudo.
6. **Compartilhar o carro** (convite por link/código): todos veem **estado do carro, manutenção e alertas**; **trajeto e localização de cada viagem só quem dirigiu vê**, a menos que ative o compartilhamento (evita uso para vigiar alguém).
7. **Assinatura — cobrada por carro** com painel; convidados não pagam. Plano, próxima cobrança, pagamento, cancelar.
8. **Ajuda:** tutoriais (instalar o APK, parear, prender o painel) e suporte.

## 5. Fluxos principais

1. **Primeiro uso:** baixar APK pelo site → criar conta → cadastrar carro → parear o painel (BLE) → conceder permissões (Bluetooth, localização "o tempo todo", notificações) com explicação de por que cada uma.
2. **Viagem:** ignição liga → painel liga e conecta ao leitor OBD → celular conecta ao painel → app grava OBD (~1/s) + GPS → painel mostra e alerta mesmo sem celular.
3. **Fim de viagem:** BLE cai e não volta em ~3 min (start-stop) → app fecha a viagem, calcula o resumo, sincroniza com o servidor → servidor chama a IA (1×/viagem ou /dia) → se houver algo, notificação + comentário na viagem.
4. **Viagem sem celular:** painel grava no SD → envia na próxima conexão; hora exata se o celular conectou em algum momento da viagem, senão data aproximada.
5. **Alerta grave** (ex.: motor muito quente): painel em tela vermelha + notificação no celular com instrução simples.

## 6. Dados (rascunho)

- **Carro:** modelo (liga à base de veículos), ano, km, cadastro de manutenção.
- **Viagem:** início/fim, trajeto GPS (opcional), séries OBD amostradas, resumo calculado (máx./médias/tempo acima de limite, consumo, códigos), comentário da IA.
- **Perfil do "normal" do carro:** faixas aprendidas por estatística (temperatura de estabilização, correções de mistura, consumo por tipo de trajeto).
- **Manutenção:** itens, prazos, histórico.
- Fica no celular e no servidor (backup e IA). **A chave da API da IA só no servidor.**

## 7. IA

Ver CLAUDE.md §0 "IA": o código calcula, a IA interpreta; 1 análise por viagem/dia + perguntas sob demanda; custo estimado por carro/mês; protótipo com o modelo mais capaz.

## 8. Privacidade e LGPD

Localização e hábitos de direção são dados pessoais: consentimento claro por tipo de dado, GPS opcional, exportar/apagar dados, controle de quem vê (carro compartilhado). Termos e política de privacidade antes do beta pago.

## 9. Fases

1. Usuário (Renegade 2018) · 2. Namorada (**Jeep Compass, ano a confirmar ~2024**; tem gateway de segurança — leitura padrão deve funcionar, apagar códigos talvez não: confirmar) · 3. Beta fechado 5–10 pessoas · 4. Venda (kit ~R$ 400–500 + assinatura ~R$ 30/mês).

## 10. Em aberto

Nome definitivo · desenho do carro (licença × estilizado × por carroceria) · formato do resumo de viagem · instalação do APK para leigos · atualização do app · base de veículos inicial (quais modelos).
