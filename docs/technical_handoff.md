# HANDOFF TÉCNICO COMPLETO  
## Potenciostato original — estado funcional, histórico do LTC2400 e retomada pós-SIICUSP

### Regra fundamental deste documento

Este documento separa deliberadamente quatro categorias:

**CONFIRMADO / MEDIDO:** existe registro experimental direto.

**OBSERVADO:** comportamento visto no experimento, sem causa necessariamente estabelecida.

**HIPÓTESE:** explicação tecnicamente plausível levantada durante o debugging, mas não demonstrada.

**NÃO DOCUMENTADO:** não há informação suficiente no histórico recuperado para afirmar.

Também é fundamental separar duas épocas do projeto:

1. **potenciostato original**, desenvolvido e utilizado até o SIICUSP;
2. **arquitetura futura com FNIRSI DPS-150**, que ainda não deve ser misturada com o circuito original.

O objetivo atual é **aperfeiçoar primeiro o potenciostato original, reintegrar corretamente o LTC2400, melhorar precisão, ruído, calibração e aquisição; somente depois integrar a DPS-150.**

---

# 1. Estado exato do potenciostato

## 1.1 Última configuração comprovadamente funcional

A última configuração que efetivamente funcionou e foi utilizada para gerar os dados finais do SIICUSP continha:

- ESP32 NodeMCU / WROOM-32D, placa de 38 pinos;
- MCP4725;
- ADS1115;
- LM324;
- TIA implementado no LM324;
- INA219 como monitor auxiliar;
- referência virtual;
- resistores de controle/proteção;
- célula externa;
- **LTC2400 fisicamente existente, porém fora da configuração final utilizada para os ensaios do SIICUSP**;
- FNIRSI DPS-150 ainda não integrada.

Esse estado está registrado no handoff pós-SIICUSP.

### Barramento I²C final

**CONFIRMADO:**

- SDA = GPIO21
- SCL = GPIO22
- MCP4725 = `0x62`
- ADS1115 = `0x48`
- INA219 = `0x40`

ADS1115:

- `GAIN_ONE`;
- conversão usada no firmware: aproximadamente `0,125 mV/LSB`.

INA219:

- configuração usada: `setCalibration_16V_400mA()`.



---

# 1.2 LM324 — pinagem física

LM324 DIP de 14 pinos:

| Pino | Função |
|---|---|
| 1 | OUT1 |
| 2 | IN1− |
| 3 | IN1+ |
| 4 | V+ |
| 5 | IN2+ |
| 6 | IN2− |
| 7 | OUT2 |
| 8 | OUT3 |
| 9 | IN3− |
| 10 | IN3+ |
| 11 | V− |
| 12 | IN4+ |
| 13 | IN4− |
| 14 | OUT4 |

Ligações finais conhecidas:

- MCP4725 OUT → LM324 p10
- LM324 p14 = nó **X**
- LM324 p6 = nó **WE**
- LM324 p7 = saída do **TIA**
- p13 ↔ p14 = realimentação direta do buffer final
- p1 ↔ p5 = jumper associado ao buffer/referência
- p8 ↔ p12 ≈ 1 kΩ



---

# 1.3 Referência virtual

Na montagem final conhecida:

```text
3V3 ── 10 kΩ ── p3 ── ~4,6 kΩ ── GND
```

Tensão observada:

\[
V_{p3}\approx 1,04-1,05\ V
\]

**CONFIRMADO.**



---

# 1.4 Mapeamento final do ADS1115

ATENÇÃO: este é o **mapeamento final do SIICUSP**, não necessariamente o mesmo usado nos testes antigos do LTC.

Configuração final:

- A0 → WE / LM324 p6
- A1 → LM324 p10 / nó de controle
- A2 → X / LM324 p14
- A3 → TIA / LM324 p7

Relações finais:

\[
E=X-WE
\]

\[
I=\frac{WE-TIA}{R_f}
\]



---

# 1.5 Resistores relevantes — distinguir época histórica da final

## Configuração final SIICUSP

**CONFIRMADO:**

\[
R_f=100\ \Omega
\]

entre:

```text
LM324 p6 ↔ LM324 p7
```

Também:

- p8 ↔ p12 ≈ 1 kΩ;
- divisor da referência: 10 kΩ e aproximadamente 4,6 kΩ;
- p13 ↔ p14 direto.



## Valores de Rf testados ao longo do desenvolvimento

Foram usados/testados:

- 1 MΩ;
- 100 kΩ;
- 10 kΩ;
- 1 kΩ;
- 100 Ω.

Na fase final, ganhos grandes saturavam o TIA com as células reais. Com 1 kΩ ainda ocorreram episódios de perda de malha; 100 Ω foi a solução utilizada nos testes finais.

### Muito importante para o LTC

Os logs antigos do LTC2400 **não pertencem à configuração final de Rf = 100 Ω**.

Em pelo menos parte da fase antiga, os próprios valores registrados permitem identificar que a corrente era calculada com aproximadamente **100 kΩ** de realimentação.

Exemplo real:

- WE ≈ 1,522625 V
- TIA ADS ≈ 1,439875 V

Diferença:

\[
82,75\ mV
\]

e o log calculou:

\[
I_{ADS}\approx0,827\ \mu A
\]

o que corresponde a aproximadamente:

\[
R_f \approx \frac{82,75mV}{0,827\mu A}\approx100k\Omega
\]

Portanto, **não usar os resultados antigos do LTC para inferir diretamente comportamento da montagem final de 100 Ω.**

---

# 1.6 Alimentação

## Montagem final

LM324:

\[
V_{CC}\approx4,5\ V
\]

Foi implementada alimentação dedicada e isolamento/desacoplamento da alimentação USB após problemas de brownout/interferência.



### ESP32

Alimentação específica de cada etapa histórica: **NÃO DOCUMENTADO com detalhe suficiente para reconstrução exata de todos os testes LTC.**

### LTC2400 durante os testes antigos

Há registro de:

\[
V_{CC,LTC}\approx4,7\ V
\]

em uma das montagens planejadas.

Também aparece referência nominal de:

\[
V_{REF}\approx4,096\ V
\]

Mas a origem física precisa dessa referência no módulo não está totalmente confirmada.

---

# 1.7 GNDs

Na montagem original existia GND comum entre instrumentação e ESP32.

Para as tentativas do LTC:

- foi utilizado GND comum;
- havia mais de um terminal rotulado GND no módulo.

Entretanto:

**NÃO DOCUMENTADO:** um esquema definitivo mostrando exatamente todos os retornos de GND, estrela de terra, ponto de conexão do LM324, ADS, MCP e LTC durante cada tentativa individual.

Isso deve ser refeito/documentado antes da nova integração.

---

# 2. Histórico completo do LTC2400

Esta é a parte crítica.

O histórico mostra pelo menos **três fases distintas**, e não uma única tentativa.

---

# 2.1 Objetivo original do LTC2400

O LTC2400 foi adicionado para aumentar a resolução de aquisição do sinal do TIA.

O ADS1115 é ADC de 16 bits. O LTC2400 foi escolhido como ADC de maior resolução nominal, 24 bits, para:

- reduzir dispersão;
- melhorar medida de pequenas variações de tensão;
- melhorar determinação da corrente do TIA;
- comparar diretamente sua leitura com o ADS1115 e multímetro.

O nó escolhido inicialmente para leitura foi:

```text
LM324 p7 = saída do TIA
```

---

# 2.2 Fase antiga — SPI inicialmente problemático

## Montagem histórica

Há registro de uma configuração com:

- LTC2400 VIN1 → LM324 p7 / TIA;
- CLK → GPIO18;
- DO → GPIO19;
- CS → GPIO5;
- divisor resistivo no caminho DO → ESP32;
- referência nominal de 4,096 V.

O divisor registrado foi:

- 10 kΩ / 18 kΩ.

A finalidade era compatibilizar o nível lógico da saída do módulo com o ESP32.

### Problema encontrado

O **clock SPI não estava chegando fisicamente ao módulo**.

Isso foi diagnosticado com **osciloscópio**.

Portanto, pelo menos uma parte dos erros iniciais não era eletroquímica nem do TIA: havia um problema de comunicação/fiação SPI.

**CONFIRMADO pelo histórico.**

Após alterações, o LTC passou a responder com dados variáveis.

---

# 2.3 Leituras claramente incorretas durante debugging da decodificação

Em uma tentativa com VIN1 conectado ao LM324 p7:

- ADS ≈ 1,62 V;
- LTC ≈ 2,304–2,319 V.

Diferença:

\[
\approx0,68\ V
\]

Isso era grande demais para considerar as duas leituras equivalentes.

Em outro teste, VIN1 foi colocado em GND.

Resultado LTC:

- `SIG=0`
- `EXR=1`
- tensão calculada ≈ **4,0955 V**

Se VIN1 estava realmente em zero, um resultado próximo de VREF era obviamente incompatível.

### Diagnóstico da época

A principal suspeita passou a ser:

- interpretação incorreta do frame;
- sinal/offset incorreto;
- bits SIG/EXR tratados de maneira inadequada;
- configuração ou entendimento incorreto do módulo.

Isso é importante: **esse teste não demonstrava carregamento do p7**, porque o erro apareceu inclusive com VIN1 aterrado.

---

# 2.4 Outro teste com entrada variando, mas decodificação ainda errada

Há registro posterior:

- p7 / VIN1 ≈ 1,40 V;
- primeiro byte `B0 = 0x07`;
- tensão decodificada ≈ **−2,11 V**.

Os dados digitais mudavam quando a entrada mudava.

Portanto:

**CONFIRMADO:** existia algum acoplamento entre entrada analógica e dados recebidos.

Mas:

**CONFIRMADO:** a interpretação numérica ainda estava incorreta.

Não era possível usar os valores em volts como medida válida.

---

# 2.5 Fase em que o LTC efetivamente apresentou comportamento útil

Esta parte corrige o handoff anterior.

Houve uma etapa em que:

- LTC2400 estava conectado ao mesmo nó analógico medido pelo ADS1115;
- foram obtidas aproximadamente **234 amostras**;
- ADS1115 apresentou dispersão de aproximadamente **6,30 mV**;
- LTC2400 apresentou dispersão de aproximadamente **0,273 mV**.

Razão aproximada:

\[
\frac{6,30}{0,273}\approx23
\]

ou seja, o LTC apresentou naquele teste cerca de **23 vezes menos dispersão**.

Também foi registrado aproximadamente:

- multímetro: **1,628 V**
- LTC2400: **1,626 V**

antes de qualquer calibração formal.

Isso constitui a evidência mais forte de que:

> **o LTC2400 chegou a funcionar de maneira plausível no projeto.**

Não significa que toda a integração estivesse correta, mas contradiz a ideia de que o ADC sempre perturbou ou nunca conseguiu ler o TIA.

---

# 2.6 Logs de 09/09/2026 — frames válidos

Existe um arquivo de monitor serial com vários frames do LTC.

Exemplo real:

```text
FRAME HEX   = 0x25C5F227
EOC         = 0
DMY         = 0
SIG         = 1
EXR         = 0
CODE24      = 6053666
TIA_LTC     = 1.477946 V
I_LTC       = 0.000000441 A
```

Simultaneamente:

```text
E_CMD       = 0.025000 V
E_MEAS      = 0.036750 V
RE / A0     = 1.559375 V
WE / A2     = 1.522625 V
TIA / A1    = 1.439875 V
I_ADS       = 0.000000827 A
```



Outro frame:

```text
TIA_LTC = 1.476999 V
I_LTC   = 0.456 µA

TIA_ADS = 1.443125 V
I_ADS   = 0.795 µA
```



Outros exemplos:

- LTC 1,478493 V / ADS 1,447375 V;
- LTC 1,477908 V / ADS 1,445625 V.
- LTC 1,481496 V / ADS 1,449375 V.

### O que isso prova?

Prova que:

- o LTC estava transmitindo frames não nulos;
- os frames variavam suavemente;
- SIG/EXR eram coerentes nesses registros;
- o valor calculado acompanhava uma região de aproximadamente 1,48 V.

### O que isso NÃO prova?

Não prova que:

- a leitura estava absolutamente calibrada;
- LTC e ADS enxergavam exatamente o mesmo potencial;
- não havia offset;
- o LTC não estava afetando o nó;
- a escala/conversão estava perfeita.

A discrepância LTC − ADS nesses logs era frequentemente da ordem de **30–40 mV**.

---

# 2.7 Diferença sistemática LTC × ADS em outra fase

Em outro log posterior, usando aparentemente uma configuração diferente, foram observados valores como:

```text
ADS TIA = 1.829250 V
LTC     = 1.887965 V
diferença = 58.715 mV
```

e:

```text
ADS TIA = 1.819125 V
LTC     = 1.878519 V
diferença = 59.394 mV
```

 

A diferença permaneceu em torno de:

\[
59-60\ mV
\]

ao longo de várias leituras.

Isso indica comportamento **sistemático**, não simplesmente ruído aleatório.

Porém, o histórico recuperado não permite determinar definitivamente se era:

- offset de calibração do LTC;
- diferença de referência;
- erro de escala;
- diferença de ponto físico de aquisição;
- erro de processamento;
- carregamento do nó;
- combinação desses fatores.

Portanto:

**CAUSA = NÃO CONFIRMADA.**

---

# 2.8 Fase posterior — nova pinagem SPI e resultado zero

Próximo do SIICUSP apareceu outra configuração planejada:

- CLK → GPIO32;
- DO → GPIO19;
- CS → GPIO23;
- VIN1 → LM324 p7;
- divisor 10 kΩ / 18 kΩ no DO;
- VREF declarado ≈ 4,096 V;
- VCC ≈ 4,7 V.

Nessa montagem foi executado um teste que retornou repetidamente:

```text
RAW=0x0
SIG=0
EXR=0
DATA24=0
V=0.000000 V
```

**OBSERVADO / CONFIRMADO.**

Ou seja, nessa configuração o microcontrolador não estava recebendo um frame útil.

A causa não foi definitivamente demonstrada.

Possibilidades discutidas:

- SPI incorreto;
- CS/CLK incorretos;
- pino do módulo interpretado incorretamente;
- fio/contato;
- timing;
- alimentação;
- arquitetura específica daquele breakout.

Nenhuma dessas hipóteses deve ser apresentada como verdade sem novo teste.

---

# 2.9 Identificação física do módulo

O LTC usado aparentemente era um **módulo/breakout**, não simplesmente o CI LTC2400 nu soldado diretamente à protoboard.

Os rótulos físicos registrados foram aproximadamente:

```text
GND
CLK
DO12
NC
SS10
VCC
GND
V+
VIN2
VIN1
GND
```

Isso é significativamente diferente da nomenclatura do CI LTC2400 puro.

Portanto:

**CONFIRMADO:** havia uma placa/módulo intermediário.

### Modelo/fabricante exato do módulo

**NÃO DOCUMENTADO.**

### Pinagem confirmada por datasheet específico do módulo

**NÃO DOCUMENTADO.**

### Fotografias

Houve fotografias durante as conversas, mas neste handoff não há uma fotografia suficientemente identificada que permita reconstruir com certeza a pinagem do breakout.

### V+ do módulo

Foi levantada a hipótese de V+ estar associado a alimentação/referência auxiliar.

**NÃO CONFIRMADO.**

### Referência interna/própria do módulo

Havia uma referência nominal usada de aproximadamente 4,096 V, mas:

**NÃO DOCUMENTADO** se:

- era gerada no próprio módulo;
- vinha de componente dedicado;
- vinha externamente;
- qual componente fornecia essa referência.

### Desacoplamento

Não existe documentação suficiente para confirmar os capacitores presentes no módulo ou adicionados externamente.

**NÃO DOCUMENTADO.**

### Condicionamento de entrada

Não foi confirmado circuito ativo entre VIN1 e o LTC.

**NÃO DOCUMENTADO.**

### Resistores/filtros na entrada analógica

Nas tentativas recuperadas, VIN1 foi ligado diretamente ao p7.

Não há confirmação de um resistor série ou RC intencional na entrada analógica.

O divisor 10 kΩ / 18 kΩ era no **DO digital**, não na entrada VIN.

---

# 3. O ponto crítico: VIN1 ligado diretamente ao LM324 p7

Essa ligação realmente aconteceu:

```text
LM324 p7 / TIA OUT
          │
          ├── ADS1115
          │
          └── LTC2400 VIN1
```

### O handoff anterior dizia:

> “introduziu carregamento no nó”.

Isso deve ser corrigido.

## O que está efetivamente demonstrado?

**CONFIRMADO:**

1. o comportamento do sistema mudou em algumas tentativas envolvendo o LTC;
2. houve discrepâncias grandes entre LTC e ADS em alguns testes;
3. houve decodificação obviamente incorreta em determinados momentos;
4. em outra fase o LTC funcionou e produziu leitura bastante estável;
5. em outra configuração SPI retornou apenas zeros.

## O que NÃO foi demonstrado?

Não há um teste A/B suficientemente limpo documentado como:

```text
mesma montagem + mesmo DAC + LTC OFF → p7 = X
mesma montagem + mesmo DAC + LTC ON  → p7 = Y
```

com todas as demais variáveis congeladas e mostrando alteração reprodutível causada exclusivamente por VIN1.

Portanto:

> **não podemos afirmar experimentalmente que a impedância de entrada/amostragem do LTC2400 carregou o p7.**

É uma hipótese tecnicamente possível, mas ainda precisa ser verificada.

---

# 4. Diagnóstico elétrico — valores recuperados

## 4.1 Estado final SIICUSP, sem LTC como parte ativa

Valores/estrutura conhecidos:

- p3 ≈ 1,04–1,05 V;
- LM324 VCC ≈ 4,5 V;
- WE = p6;
- TIA = p7;
- p10 = comando da malha;
- X = p14;
- Rf = 100 Ω.

Protocolos finais demonstraram:

- erro \(|p10-X|\) geralmente pequeno;
- limite de segurança adotado: ≤15 mV;
- TIA mantido na região de operação;
- corrente dentro de ±2 mA.



---

# 4.2 Fase histórica LTC — 09/09

### Exemplo 1

| Grandeza | Valor |
|---|---:|
| E_CMD | 25,000 mV |
| E_MEAS | 36,750 mV |
| RE/A0 | 1,559375 V |
| WE/A2 | 1,522625 V |
| TIA/ADS A1 | 1,439875 V |
| TIA/LTC | 1,477946 V |
| I_ADS | 0,827 µA |
| I_LTC | 0,441 µA |
| LTC−ADS | ~38,1 mV |



### Exemplo 2

| Grandeza | Valor |
|---|---:|
| E_MEAS | 36,625 mV |
| RE | 1,559250 V |
| WE | 1,522625 V |
| TIA ADS | 1,443125 V |
| TIA LTC | 1,476999 V |
| I_ADS | 0,795 µA |
| I_LTC | 0,456 µA |



### Exemplo 3

| Grandeza | Valor |
|---|---:|
| RE | 1,566000 V |
| WE | 1,529250 V |
| TIA ADS | 1,449375 V |
| TIA LTC | 1,481496 V |
| I_ADS | 0,799 µA |
| I_LTC | 0,483 µA |



---

# 4.3 Outra fase — diferença ~60 mV

Exemplo:

| Grandeza | Valor |
|---|---:|
| DAC | 2123 |
| ADS X | 1,614000 V |
| ADS WE | 1,613875 V |
| E | +0,125 mV |
| ADS TIA | 1,829250 V |
| LTC | 1,887965 V |
| LTC−ADS | 58,715 mV |
| INA current | 0,0000 mA |



Em outro ponto:

| Grandeza | Valor |
|---|---:|
| DAC | 2135 |
| E | 9,625 mV |
| ADS TIA | 1,819125 V |
| LTC | 1,878519 V |
| LTC−ADS | 59,394 mV |



A diferença permanecia bastante estável.

Isso parece muito mais um **offset/escala sistemática** do que ruído simples, mas a causa não está demonstrada.

---

# 4.4 Teste externo registrado

Há registro de teste com fonte externa através de resistor de 10 kΩ:

- fonte ≈ 2,00 V;
- p6 ≈ 2,60 V;
- X ≈ 0,85 V;
- p7 ≈ 0,45 V;
- WE−RE ≈ 1,75 V.

O contexto completo e a interpretação final desse teste não estão suficientemente recuperados.

Portanto:

**resultado registrado, diagnóstico NÃO DOCUMENTADO.**

---

# 5. Firmware e comunicação

## 5.1 Último firmware funcional do potenciostato

O firmware final usado no SIICUSP controlava:

- MCP4725;
- ADS1115;
- INA219;
- varredura DAC;
- cálculo de E;
- cálculo de I;
- limites de segurança;
- média de amostras;
- logging serial.

Parâmetros finais:

```text
DAC_MIN    = 3046
DAC_CENTER = 3055
DAC_MAX    = 3064
ciclos     = 2
step delay nominal ≈ 300 ms
```



A leitura do ADS era convertida usando aproximadamente:

```text
0.125 mV / LSB
```

e:

\[
E=A2-A0
\]

na configuração final, pois:

- A2 = X;
- A0 = WE.

Corrente:

\[
I=\frac{A0-A3}{100\Omega}
\]

pois:

- A0 = WE;
- A3 = TIA.

---

# 5.2 Atenção: firmware antigo do LTC tinha outro mapeamento

Nos logs de setembro:

```text
RE / A0
TIA / A1
WE / A2
```

Portanto, nessa fase:

- A0 = RE;
- A1 = TIA;
- A2 = WE.

Esse é **mapeamento histórico**.

Não deve ser reutilizado como se fosse o mapeamento final do SIICUSP.

---

# 5.3 Comunicação SPI do LTC

Duas configurações aparecem no histórico.

## Configuração antiga que chegou a produzir dados úteis

```text
CLK = GPIO18
DO  = GPIO19
CS  = GPIO5
```

Com divisor lógico no DO.

## Configuração posterior

```text
CLK = GPIO32
DO  = GPIO19
CS  = GPIO23
```

Essa configuração apresentou teste repetido em zero.

### Bibliotecas

Nome exato da biblioteca LTC2400 utilizada:

**NÃO DOCUMENTADO com segurança.**

Pelo histórico, houve código de leitura manual de frame SPI e interpretação dos bits:

- EOC;
- DMY;
- SIG;
- EXR;
- CODE24.

Mas a versão integral do sketch que gerou os melhores resultados não está presente no material atualmente recuperado.

Portanto:

> **não reconstruir esse firmware “de memória” e chamá-lo de versão original.**

---

# 5.4 Testamos LTC e ADS simultaneamente?

**SIM.**

Há logs contendo no mesmo ciclo:

- ADS RE;
- ADS WE;
- ADS TIA;
- LTC frame;
- TIA_LTC;
- I_ADS;
- I_LTC.



Essa é uma evidência importante para a retomada.

---

# 5.5 Teste do LTC isolado

Foi feito pelo menos um teste simples de entrada:

- VIN1 → GND.

Porém ele retornou ~4,0955 V por erro de interpretação/configuração naquela etapa.

Não há registro suficiente de um teste metrológico completo isolado do tipo:

```text
VIN=0
VIN=1,000 V
VIN=2,000 V
VIN=3,000 V
```

medido simultaneamente por DMM e LTC com toda a cadeia analógica desconectada.

Portanto:

**teste isolado completo = NÃO DOCUMENTADO.**

Esse é um dos principais testes que faltam agora.

---

# 6. Integridade do circuito após as tentativas

## Componentes queimados

**NÃO HÁ REGISTRO de componente queimado devido ao LTC.**

## Aquecimento

**NÃO DOCUMENTADO / nenhuma ocorrência registrada.**

## Curto-circuito

Não há evidência documentada de curto causado pelo LTC.

## Tensão perigosa

Houve leituras anômalas, mas não há registro de tensão física ultrapassando limites de componente em consequência do LTC.

## Substituição de componentes por dano

**NÃO DOCUMENTADO.**

## Recuperação do potenciostato

O fato mais importante:

Depois das fases problemáticas com LTC, o potenciostato foi:

- reconfigurado;
- teve Rf progressivamente reduzido;
- estabilizado;
- utilizado para dummy;
- utilizado em célula real;
- utilizado para todas as células do SIICUSP.

Portanto:

> **o circuito original voltou a operar e não ficou permanentemente danificado pelas tentativas do LTC.**

Isso é comprovado experimentalmente pelo funcionamento posterior.

Entretanto, não existe necessariamente um teste imediatamente “LTC plugado → falhou / LTC removido → instantaneamente voltou”.

Logo:

**recuperação global posterior = confirmada.**

**causalidade direta da retirada do LTC = não comprovada.**

---

# 7. O que aprendemos com as falhas

## 7.1 Fatos confirmados experimentalmente

1. O LTC2400 chegou a produzir leituras plausíveis.
2. Em um teste antigo ele mostrou dispersão muito menor que o ADS1115.
3. Houve leitura LTC próxima à medida do multímetro em uma etapa.
4. Em outras etapas houve offsets de dezenas ou centenas de mV.
5. Em determinado momento, VIN em GND foi interpretado incorretamente como próximo de VREF.
6. Em outro teste uma entrada positiva foi interpretada como aproximadamente −2,11 V.
7. O clock SPI em uma montagem não chegava fisicamente ao módulo, constatado com osciloscópio.
8. Outra pinagem SPI retornou frames zero.
9. Em setembro existiram frames não nulos e aparentemente válidos.
10. O potenciostato continuou funcional posteriormente.

---

# 7.2 Hipótese: carregamento da saída do TIA

**PLAUSÍVEL, MAS NÃO CONFIRMADA.**

Por que foi considerada?

Porque VIN1 foi ligado diretamente à saída de um TIA sensível.

Um ADC sigma-delta pode ter corrente dinâmica de entrada, comutação interna, capacitores de amostragem ou exigências específicas de driver.

Porém:

- houve fase em que o LTC funcionou no p7;
- não existe teste A/B isolando apenas sua conexão;
- várias falhas eram claramente digitais/decodificação.

Portanto não podemos dizer:

> “o LTC carregava o TIA e por isso deu errado”.

Forma correta:

> “carregamento/perturbação do TIA pelo LTC permaneceu uma possibilidade e deve ser testado experimentalmente.”

---

# 7.3 Hipótese: impedância de entrada inadequada

Mesma situação.

**Tecnicamente possível.**

**Experimentalmente não demonstrada.**

Precisamos confirmar a arquitetura real do breakout e características de VIN1.

---

# 7.4 Hipótese: amostragem interna do ADC perturbando o TIA

**Plausível. Não demonstrada.**

Só poderá ser avaliada com:

- LTC isolado;
- buffer;
- resistor série/RC conforme datasheet;
- comparação de p7 com e sem ADC conectado.

---

# 7.5 Referência elétrica incorreta

**FORTEMENTE SUSPEITA em algumas fases**, pois:

- VIN=GND chegou a virar ~4,0955 V;
- leituras apresentaram offsets sistemáticos;
- função de V+, VIN1 e VIN2 do módulo não foi completamente estabelecida.

Mas ainda:

**causa exata = NÃO CONFIRMADA.**

---

# 7.6 Decodificação SPI incorreta

Essa foi **definitivamente um problema em pelo menos uma fase**.

Evidências:

- GND interpretado como quase VREF;
- entrada ~1,4 V interpretada como −2,11 V;
- bits SIG/EXR inconsistentes com a entrada.

Portanto:

**CONFIRMADO: houve pelo menos uma implementação de decodificação incorreta.**

---

# 7.7 Clock/fiação SPI

Também **CONFIRMADO**:

o clock não estava chegando ao módulo em uma montagem e isso só foi descoberto com osciloscópio.

Isso mostra que antes de culpar o TIA é obrigatório validar a interface digital fisicamente.

---

# 7.8 Ruído

O LTC demonstrou potencial para ser melhor que o ADS em ruído/dispersão.

No teste recuperado:

- ADS std ≈ 6,30 mV;
- LTC std ≈ 0,273 mV.

Portanto, a ideia de reintegrá-lo é tecnicamente motivada pelos próprios dados do projeto.

---

# 8. Como retomar sem repetir os erros

## 8.1 Ponto comprovadamente funcional

Começar exatamente no potenciostato final:

```text
ESP32 WROOM-32D
MCP4725 0x62
ADS1115 0x48
INA219 0x40
LM324
Rf = 100 Ω
ADS:
 A0 = WE/p6
 A1 = p10
 A2 = X/p14
 A3 = TIA/p7
```

MCP OUT → p10.

p6 ↔ p7 = 100 Ω.

p13 ↔ p14 direto.

p8 ↔ p12 ≈ 1 kΩ.

p3 ≈ 1,05 V.



---

# 8.2 O que deve permanecer desconectado no primeiro momento

Ao retomar:

**MANTER DESCONECTADO do p7:**

```text
LTC VIN1
```

até o LTC ser validado isoladamente.

Também não alterar inicialmente:

- Rf;
- ADS;
- MCP;
- LM324;
- protocolo DAC;
- alimentação analógica.

A DPS-150 também deve permanecer fora dessa etapa.

---

# 8.3 Primeiro teste do potenciostato

Antes do LTC:

1. ligar o circuito original;
2. scanner I²C;
3. confirmar:
   - MCP 0x62;
   - ADS 0x48;
   - INA 0x40;
4. medir:
   - p3;
   - p6;
   - p7;
   - p10;
   - p14;
   - VCC LM324;
5. rodar dummy resistivo;
6. confirmar que a malha continua funcional.

Isso cria o **baseline 2026-10-28**.

---

# 8.4 Primeiro teste seguro do LTC

Não ligar VIN1 ao TIA.

Primeiro validar o LTC sozinho com uma fonte DC conhecida.

Sequência ideal:

```text
VIN1 = 0 V
VIN1 = tensão intermediária conhecida
VIN1 = outra tensão conhecida
```

Medir cada uma simultaneamente com DMM.

O objetivo nesse primeiro momento não é resolução de 24 bits.

É provar:

```text
entrada física → frame correto → tensão correta
```

Antes disso precisamos identificar corretamente o módulo.

---

# 8.5 Informações que precisamos levantar antes de escrever novo firmware definitivo

Precisamos fotografar/registrar:

1. frente e verso do módulo LTC;
2. inscrições dos CIs;
3. todos os rótulos de pinos;
4. onde VIN1 realmente chega;
5. função de VIN2;
6. função de V+;
7. fonte de VREF;
8. tensão real de VREF com multímetro;
9. tensão real de VCC;
10. relação entre GNDs;
11. eventual regulador/referência onboard;
12. capacitores existentes;
13. eventual clock onboard;
14. modelo/fabricante do breakout.

Sem isso, qualquer esquema novo tem risco de repetir os erros anteriores.

---

# 8.6 Precisaremos de buffer?

Resposta correta com base no histórico:

> **Ainda não sabemos.**

Um buffer é tecnicamente uma solução plausível para isolar o TIA do ADC.

Mas o histórico **não demonstrou que a impedância do LTC era a causa da falha**.

Portanto o procedimento correto é:

1. validar LTC isolado;
2. medir o potenciostato sem LTC;
3. conectar LTC diretamente de forma controlada;
4. verificar se p7 muda;
5. se p7 for perturbado, aí testar buffer.

Não assumir o buffer antes do teste.

---

# 8.7 Hardware atual permite buffer?

Provavelmente existe possibilidade de adicionar estágio de buffer, mas:

**NÃO DOCUMENTADO** se há um amplificador operacional livre adequado na montagem atual.

O LM324 já está utilizando seus quatro amplificadores em funções do potenciostato.

Portanto, um buffer adicional provavelmente exigiria componente separado ou revisão de um estágio.

Não alterar isso antes de caracterizar a necessidade.

---

# 9. Dados/documentos relevantes

## Evidência 1 — handoff pós-SIICUSP

Arquivo:

**Markdown colado(1).md**

Contém:

- hardware final;
- pinagem LM324;
- I²C;
- mapeamento ADS final;
- Rf final;
- protocolo DAC;
- limites de segurança;
- estado do LTC;
- arquitetura futura DPS.



---

## Evidência 2 — log LTC de 09/09/2026

Arquivo:

**Texto colado(20260909-193045).txt**

É uma das evidências mais importantes.

Contém simultaneamente:

- E_CMD;
- E_MEAS;
- RE;
- WE;
- TIA ADS;
- frame hexadecimal LTC;
- EOC;
- DMY;
- SIG;
- EXR;
- CODE24;
- TIA_LTC;
- I_LTC;
- diferença entre ADCs.

Exemplo:

LTC ≈ 1,477946 V enquanto ADS TIA ≈ 1,439875 V.

---

## Evidência 3 — logs com offset ~59 mV

Arquivo:

**Texto colado(5).txt**

Exemplos:

- ADS TIA ≈ 1,82925 V;
- LTC ≈ 1,88797 V;
- diferença ≈ 58,72 mV.

E em outro setpoint:

- ADS ≈ 1,81913 V;
- LTC ≈ 1,87852 V;
- diferença ≈ 59,39 mV.

Esse arquivo é relevante para investigar offset/calibração.

---

## Evidência 4 — teste da cadeia sem o LTC final

Há logs posteriores do potenciostato, inclusive um teste em que p7 entrou próximo ao rail:

```text
TIA média = 3,296042 V
TIA máximo = 3,300875 V
WE-TIA média = -1,737660 V
```



Isso documenta que saturações/perdas de operação também aconteceram **independentemente de podermos atribuí-las ao LTC**.

Portanto é errado usar toda saturação histórica como evidência contra o LTC.

---

# 10. HANDOFF FINAL

## A. Hardware comprovadamente funcional

Potenciostato de referência:

```text
ESP32 WROOM-32D

I2C:
GPIO21 SDA
GPIO22 SCL

MCP4725 = 0x62
ADS1115 = 0x48
INA219  = 0x40

LM324:
p3  ≈ 1,05 V referência
p6  = WE
p7  = TIA OUT
p10 = entrada do controle a partir do MCP4725
p14 = X

p6 ↔ p7 = 100 Ω
p8 ↔ p12 ≈ 1 kΩ
p13 ↔ p14 direto

ADS final:
A0 = WE
A1 = p10
A2 = X
A3 = TIA
```

Alimentação LM324 ≈ 4,5 V.

LTC fora da configuração final do SIICUSP.

---

## B. Histórico das tentativas do LTC2400

### Fase 1
SPI original aproximadamente:

```text
CLK GPIO18
DO  GPIO19
CS  GPIO5
```

VIN1 → p7.

Clock inicialmente não chegava ao módulo; diagnosticado com osciloscópio.

### Fase 2
Decodificação incorreta:

- p7 ~1,62 V;
- LTC ~2,30 V;
- VIN1=GND → ~4,0955 V;
- entrada ~1,40 V → cálculo ~−2,11 V.

### Fase 3
LTC passou a fornecer dados úteis.

Comparação antiga:

- ADS std ~6,30 mV;
- LTC std ~0,273 mV;
- DMM ~1,628 V;
- LTC ~1,626 V.

### Fase 4
09/09:

frames válidos e estáveis, LTC em torno de 1,477–1,482 V.

ADS do mesmo experimento lia aproximadamente 1,44–1,45 V.

Offset entre os dois de algumas dezenas de mV.

### Fase 5
Outro firmware/montagem produziu LTC aproximadamente 59–60 mV acima do ADS.

### Fase 6
SPI posterior:

```text
CLK GPIO32
DO  GPIO19
CS  GPIO23
```

retornou:

```text
RAW = 0
DATA24 = 0
V = 0
```

Integração abandonada antes do SIICUSP.

---

## C. Falhas confirmadas

- em uma montagem o clock não chegava fisicamente ao módulo;
- houve implementação/decodificação SPI incorreta;
- houve leituras fisicamente incompatíveis com a entrada;
- houve offset significativo entre LTC e ADS;
- uma configuração posterior retornou apenas zeros;
- LTC não chegou à configuração final SIICUSP.

---

## D. Hipóteses NÃO confirmadas

- LTC carregando p7;
- impedância de entrada inadequada;
- amostragem interna perturbando TIA;
- necessidade obrigatória de buffer;
- problema de GND como causa principal;
- VREF como única causa do offset;
- ruído do LTC causando perda de malha.

Nenhuma deve ser tratada como fato.

---

## E. Última configuração elétrica conhecida

Usar como baseline:

```text
Rf = 100 Ω
MCP OUT → p10

ADS:
A0 → p6 WE
A1 → p10
A2 → p14 X
A3 → p7 TIA
```

DPS-150 fora do circuito.

LTC inicialmente desconectado.

---

## F. Código e comunicação

Firmware final SIICUSP:

```text
DAC 3046–3064
centro 3055
2 ciclos
delay nominal ~300 ms
```

Equações:

\[
E=X-WE
\]

\[
I=(WE-TIA)/100\Omega
\]

Firmware LTC histórico completo:

**NÃO RECUPERADO integralmente.**

SPI histórica que chegou a funcionar:

```text
CLK18
DO19
CS5
```

SPI posterior problemática:

```text
CLK32
DO19
CS23
```

---

## G. Informações que ainda precisamos levantar

**PRIORIDADE MÁXIMA:**

- fotos atuais do módulo LTC;
- frente e verso;
- texto dos componentes;
- confirmar se é realmente breakout LTC2400 e qual fabricante;
- função de V+;
- função de VIN1/VIN2;
- medir VREF;
- medir VCC;
- verificar GND;
- verificar clock;
- verificar CS;
- verificar DO;
- identificar eventual circuito de referência onboard;
- recuperar/recriar corretamente o parser do frame;
- medir LTC isolado contra DMM;
- repetir teste LTC vs ADS no mesmo nó;
- só então testar influência sobre p7.

---

## H. Procedimento inicial recomendado para retomar a integração

### ETAPA 0 — NÃO ALTERAR O POTENCIOSTATO

**MANTER:**

- MCP;
- ADS;
- INA219;
- LM324;
- Rf 100 Ω;
- mapeamento ADS final;
- alimentação atual.

**NÃO conectar ainda:**

- VIN1 LTC → p7;
- DPS-150.

### ETAPA 1 — confirmar baseline

Rodar o potenciostato atual sem LTC.

Registrar:

```text
p3
p6
p7
p8
p10
p12
p14
VCC LM324
ADS A0/A1/A2/A3
p10-X
E
I
```

### ETAPA 2 — identificar fisicamente o LTC

Tirar fotos legíveis frente/verso.

Só depois congelar a pinagem.

### ETAPA 3 — LTC isolado

Sem conexão ao TIA.

Aplicar tensão DC conhecida ao VIN.

Comparar:

```text
multímetro ↔ LTC raw ↔ LTC convertido
```

Primeiro provar:

- zero;
- polaridade;
- escala;
- VREF;
- SIG;
- EXR;
- CODE24.

### ETAPA 4 — validar comunicação

Confirmar fisicamente com instrumento:

- CLK;
- CS;
- DO.

Não confiar apenas no código.

### ETAPA 5 — comparação controlada

Depois que o LTC estiver correto isoladamente:

1. medir p7 sem LTC;
2. conectar VIN1;
3. repetir exatamente o mesmo estado;
4. comparar p7, WE, X e p10−X.

Só esse experimento permitirá responder:

> “o LTC realmente carrega o TIA?”

### ETAPA 6 — decidir sobre buffer

Se a conexão direta alterar p7 ou a estabilidade da malha de forma reprodutível, aí sim projetar buffer/condicionamento.

Se não alterar, não adicionar complexidade desnecessária.

---

# CONCLUSÃO TÉCNICA

O ponto de partida correto não é “o LTC2400 deu errado porque carregou o TIA”.

O histórico real é mais interessante:

> **o LTC2400 já chegou a funcionar e demonstrou potencial de reduzir significativamente a dispersão da aquisição, mas sua integração nunca foi completamente fechada porque diferentes versões de pinagem, comunicação, referência e decodificação produziram resultados inconsistentes.**

A hipótese de carregamento do p7 permanece aberta.

O potenciostato que deve ser preservado como referência é o sistema final utilizado no SIICUSP:

\[
ESP32 + MCP4725 + LM324 + ADS1115 + INA219
\]

com:

\[
R_f=100\Omega
\]

e ADS:

```text
A0 = WE
A1 = p10
A2 = X
A3 = TIA
```

A retomada correta deve acontecer em duas cadeias inicialmente independentes:

```text
POTENCIOSTATO ORIGINAL → provar que continua OK

LTC2400 ISOLADO → provar comunicação + escala + referência
```

Somente depois:

```text
LTC2400 + TIA
```

e apenas depois de fechar essa etapa:

```text
DPS-150
```

Esse é o último estado técnico seguro e fiel ao histórico recuperado.
