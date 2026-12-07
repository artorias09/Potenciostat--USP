# MAPA ELÉTRICO INTEGRAL DO POTENCIOSTATO

## Convenções de confiança

**CONFIRMADO POR TESTE** — ligação/estado foi efetivamente usado em configuração funcional ou medido.

**REGISTRADO NO HISTÓRICO** — ligação foi explicitamente descrita, embora não necessariamente validada isoladamente.

**INFERIDO** — a topologia sugere fortemente a ligação, mas ela não foi explicitamente registrada na versão final.

**NÃO DOCUMENTADO** — não há evidência suficiente para declarar a ligação.

---

# 1. ESP32 WROOM-32D — conexões recuperadas

A placa utilizada no potenciostato final é descrita como **ESP32 NodeMCU / WROOM-32D de 38 pinos**. O circuito final usa I²C em GPIO21/22; o LTC foi removido da configuração usada no SIICUSP.

## 1.1 GPIOs documentados

| GPIO | Origem | Destino | Função | Estado final SIICUSP | Evidência |
|---|---|---|---|---|---|
| 5 | ESP32 | LTC2400 `SS10`/CS | Chip Select SPI | **Livre após retirada do LTC** | Histórico LTC A |
| 18 | ESP32 | LTC2400 CLK | Clock SPI | **Livre após retirada do LTC** | Histórico LTC A |
| 19 | LTC2400 DO | ESP32 GPIO19 | Dados SPI MISO | **Livre após retirada do LTC** | Histórico LTC A e B |
| 21 | ESP32 | SDA de MCP4725 + ADS1115 + INA219 | Barramento I²C SDA | **MANTIDO** | CONFIRMADO |
| 22 | ESP32 | SCL de MCP4725 + ADS1115 + INA219 | Barramento I²C SCL | **MANTIDO** | CONFIRMADO |
| 23 | ESP32 | LTC2400 `SS10`/CS | Chip Select SPI | **Livre após retirada do LTC** | Histórico LTC B |
| 32 | ESP32 | LTC2400 CLK | Clock SPI | **Livre após retirada do LTC** | Histórico LTC B |

I²C final:

```text
GPIO21 ── SDA ──┬── MCP4725
                ├── ADS1115
                └── INA219

GPIO22 ── SCL ──┬── MCP4725
                ├── ADS1115
                └── INA219
```

Os endereços usados eram:

```text
MCP4725  0x62
ADS1115  0x48
INA219   0x40
```



## 1.2 Pino físico da placa

Número físico do header para GPIO5/18/19/21/22/23/32:

**NÃO DOCUMENTADO.**

Embora seja possível encontrar pinouts genéricos de ESP32 DevKit, isso não deve ser usado para reconstruir esta bancada sem conferir a placa real.

## 1.3 Restante dos 38 pinos

Não existe no histórico uma tabela física dos 38 terminais da placa.

Portanto:

- GPIO utilizado fora dos listados acima: **NÃO DOCUMENTADO**;
- todos os demais GPIOs não devem ser declarados “livres” apenas porque não aparecem no histórico;
- os únicos GPIOs que podemos chamar de **historicamente usados pelo LTC e hoje não necessários ao circuito final** são:

```text
GPIO5
GPIO18
GPIO19
GPIO23
GPIO32
```

Para reintegração do LTC, os candidatos mais seguros historicamente são justamente os conjuntos já testados:

```text
A: CLK=18, DO=19, CS=5
B: CLK=32, DO=19, CS=23
```

O conjunto A é o que possui histórico de leituras plausíveis.

---

# 2. LM324 — reconstrução física dos 14 pinos

Pinagem do encapsulamento DIP:

| Pino | Função |
|---:|---|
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



---

## 2.1 AMP1 — p1, p2, p3

### Função histórica

O registro validado de 27/08 identificava:

```text
AMP1 = p1/p2/p3
Função = geração/buffer de VREF
```

Naquela versão:

\[
V_{REF}\approx1,62V
\]

Na configuração final, a referência foi alterada para aproximadamente:

\[
1,04-1,05V
\]

por meio de:

```text
3V3
 │
10 kΩ
 │
 ├──── p3 LM324
 │
~4,6 kΩ
 │
GND
```



### p1 — OUT1

Final conhecido:

```text
p1 ───────── p5
```

Função:

- saída do buffer de referência;
- fornece a referência ao terminal não inversor do TIA.

**REGISTRADO NO HISTÓRICO.**

### p2 — IN1−

Na função de buffer de VREF, espera-se:

```text
p2 ← p1
```

mas essa ligação não aparece explicitamente no handoff da versão final.

Classificação:

**INFERIDO com alta confiança para a topologia de seguidor, porém NÃO CONFIRMADO na versão final.**

Antes de mexer:

> verificar continuidade física p1 ↔ p2.

### p3 — IN1+

Final:

```text
3V3 ─10k─┬─ p3
         │
       ~4,6k
         │
        GND
```

Medido:

```text
~1,04–1,05 V
```

**CONFIRMADO.**

---

# 2.2 AMP2 — p5, p6, p7 — TIA

Este é o amplificador de transimpedância.

## p5 — IN2+

Ligação conhecida:

```text
p5 ← p1
```

Logo, p5 recebe a referência bufferizada.

**REGISTRADO.**

## p6 — IN2−

Nó final:

```text
p6 = WE
```

Também recebe o resistor de feedback vindo de p7:

```text
p7 ── Rf ── p6
```

No circuito final:

\[
R_f=100\Omega
\]



Este pino também era adquirido pelo:

```text
ADS1115 A0
```

na versão final.

## p7 — OUT2

Nó:

```text
p7 = TIA OUT
```

Ligações finais conhecidas:

```text
p7 ── Rf=100Ω ── p6
p7 ───────────── ADS1115 A3
```

Historicamente também:

```text
p7 ───────────── LTC2400 VIN1
```

durante testes com o LTC.

Na versão final do SIICUSP:

```text
LTC VIN1 → p7
```

**NÃO permaneceu conectado.**

---

# 2.3 AMP3 — p8, p9, p10 — controlador

## p10 — IN3+

Ligação final conhecida:

```text
MCP4725 OUT ───── p10
```

Sem resistor ou filtro documentado nesse caminho.

**REGISTRADO / funcional.**

Houve inclusive uma falha antiga em que p10 foi acidentalmente aterrado; ao remover o jumper indevido, o MCP voltou a comandar o estágio.

## p9 — IN3−

Na versão validada de agosto:

```text
p9 ← nó X
```

Era a realimentação da malha.

Na montagem final, X passou a estar explicitamente associado a p14.

Logo a topologia necessária seria:

```text
p14/X ───── p9
```

Porém a ligação p14→p9 não aparece explicitamente no último handoff.

Classificação:

**CONFIRMADO na arquitetura histórica; INFERIDO na montagem final.**

Antes de qualquer alteração, verificar continuidade:

```text
p9 ↔ p14/X
```

## p8 — OUT3

Saída do controlador.

Na versão antiga com dummy:

```text
p8 → resistor série → célula/dummy → WE
```

Na versão final há registro explícito:

```text
p8 ── ~1 kΩ ── p12
```



Medidas históricas variaram conforme a época; não existe uma tensão nominal final única.

---

# 2.4 AMP4 — p12, p13, p14 — buffer final

Este quarto amplificador não fazia parte da descrição simplificada inicial de agosto, mas aparece claramente no estado final.

## p12 — IN4+

Recebe:

```text
p8 ── ~1 kΩ ── p12
```

## p13 — IN4−

Ligação:

```text
p13 ↔ p14
```

## p14 — OUT4

Ligação:

```text
p14 = X
```

Também:

```text
p14 ─── ADS1115 A2
```

Assim, o AMP4 está configurado como buffer/seguidor:

```text
                 ┌───────────────┐
p8 ──1k── p12(+) │               │
                 │    AMP4       ├── p14 = X
p14 ───── p13(−) │               │
                 └───────────────┘
```

Isso é consistente com:

```text
p13 ↔ p14 = feedback direto
```

e p14=X.

---

# 2.5 Visão funcional dos quatro amplificadores

```text
AMP1 — REFERÊNCIA
3V3 ─10k─┬── p3(+)
         │
       4,6k
         │
        GND

p1 = saída VREF
p2 = feedback do buffer [INFERIDO]
p1 ───────── p5


AMP2 — TIA
VREF/p1 ───────── p5(+)

WE ────────────── p6(−)
                   │
                  Rf
                   │
p7/TIA OUT ────────┘

p7 → ADS A3


AMP3 — CONTROLE
MCP4725 OUT ────── p10(+)

X ──────────────── p9(−) [histórico confirmado; final a verificar]

p8 = saída de controle


AMP4 — BUFFER DE X
p8 ──1k── p12(+)

p14 ───── p13(−)

p14 = X
p14 → ADS A2
```

---

# 3. MCP4725

Endereço final:

```text
0x62
```

Alimentação usada historicamente:

```text
3,3 V
```

Na versão validada de agosto, MCP4725 estava explicitamente alimentado em 3,3 V.

## Ligações

| MCP4725 | Destino | Estado |
|---|---|---|
| VCC | 3V3 | REGISTRADO |
| GND | GND comum | REGISTRADO |
| SDA | GPIO21 | CONFIRMADO |
| SCL | GPIO22 | CONFIRMADO |
| OUT | LM324 p10 | CONFIRMADO |
| A0/address | configuração que resultou em 0x62 | ligação física NÃO DOCUMENTADA |

Caminho do OUT:

```text
MCP4725 OUT ───────── LM324 p10
```

Não há resistor série, capacitor ou filtro documentado neste caminho.

Portanto:

**não adicionar nada entre OUT e p10 ao reconstruir o estado original.**

---

# 4. ADS1115

Endereço:

```text
0x48
```

Modo final:

```text
GAIN_ONE
~0,125 mV/LSB
```



## Ligações digitais/alimentação

| ADS1115 | Destino |
|---|---|
| VDD | alimentação do barramento de módulos — tensão exata final NÃO DOCUMENTADA |
| GND | GND comum |
| SDA | GPIO21 |
| SCL | GPIO22 |
| ADDR | configuração correspondente a 0x48; ligação física NÃO DOCUMENTADA |
| ALERT/RDY | NÃO DOCUMENTADO / aparentemente não usado |

---

## 4.1 Configuração histórica — fase inicial/LTC

Na fase de agosto/setembro:

```text
A0 = X / RE
A1 = TIA
A2 = WE
```

Em logs de setembro aparece explicitamente:

```text
RE / A0
TIA / A1
WE / A2
```

A3 nessa fase:

**NÃO DOCUMENTADO ou não utilizado nos logs recuperados.**

Esta configuração não deve ser misturada com o firmware final.

---

## 4.2 Configuração final SIICUSP

```text
A0 ───── LM324 p6  = WE
A1 ───── LM324 p10 = controle
A2 ───── LM324 p14 = X
A3 ───── LM324 p7  = TIA
```



Firmware:

\[
E=A2-A0=X-WE
\]

\[
I=\frac{A0-A3}{100\Omega}
\]

---

# 5. INA219

Endereço:

```text
0x40
```

Firmware:

```text
setCalibration_16V_400mA()
```



## Ligações confirmadas

```text
VCC → barramento de alimentação do módulo
GND → GND comum
SDA → GPIO21
SCL → GPIO22
```

## VIN+ e VIN−

Aqui existe uma lacuna importante.

O diagrama de arquitetura produzido durante o projeto mostra o INA219 como medidor independente em série, usando o shunt interno de aproximadamente 0,1 Ω, mas esse diagrama é documentação conceitual e não prova a posição física exata na protoboard final.

O histórico confirma leituras como:

```text
INA Bus
INA Shunt
INA Current
```

portanto o caminho de medição chegou a ser eletricamente conectado.

Entretanto:

**terminal exato da célula → VIN+ e VIN− → próximo nó não foi preservado em forma de netlist.**

Logo:

```text
VIN+ = NÃO DOCUMENTADO com segurança
VIN− = NÃO DOCUMENTADO com segurança
```

Não presumir que o INA219 continua fisicamente em série hoje.

Também não há resistor shunt externo registrado para ele; o módulo utiliza seu próprio shunt.

---

# 6. LTC2400 — reconstrução física

## 6.1 O que era o hardware

Não era apenas o CI LTC2400 solto.

O histórico registra um **módulo/breakout** com terminais rotulados aproximadamente:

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

O fabricante/modelo exato do breakout:

**NÃO DOCUMENTADO.**

Não assumir que `DO12` significa “GPIO12” nem que `SS10` significa “GPIO10”.

Esses são rótulos impressos no módulo ou nomes usados durante o debugging; a interpretação funcional foi:

```text
DO12 → saída de dados
SS10 → chip select
```

mas a origem dos números 12 e 10 continua **NÃO CONFIRMADA**.

---

# 6.2 Configuração A — fase SPI 18/19/5

Esta é a configuração histórica mais importante porque foi a que chegou a produzir dados plausíveis.

```text
LTC CLK  ───── GPIO18
LTC DO   ───── divisor lógico ───── GPIO19
LTC SS   ───── GPIO5
LTC VIN1 ───── LM324 p7 / TIA OUT
LTC GND  ───── GND comum
```

### Divisor lógico DO → GPIO19

Foi registrado:

```text
10 kΩ / 18 kΩ
```

Função:

reduzir nível lógico do DO antes do ESP32.

A topologia exata de qual resistor estava “em cima” e qual estava para GND não foi preservada de forma inequívoca.

Portanto:

```text
DO ── [10k/18k divider] ── GPIO19
```

é confirmado como conceito;

mas:

```text
DO─10k─nó─18k─GND
```

versus

```text
DO─18k─nó─10k─GND
```

**NÃO DEVE SER ASSUMIDO sem fotografia/medição.**

### VIN1

```text
VIN1 → LM324 p7
```

sem resistor série/RC documentado.

### VIN2

**NÃO DOCUMENTADO.**

### VCC

Há registro histórico de aproximadamente:

```text
VCC ≈ 4,7 V
```

mas não ficou preservado exatamente qual fonte/barramento alimentava esse pino.

### V+

Função/conexão:

**NÃO DOCUMENTADO.**

### Referência

Foi usada no código uma referência nominal de aproximadamente:

```text
4,096 V
```

mas não sabemos documentalmente se ela era:

- interna ao breakout;
- gerada por componente onboard;
- ligada a V+;
- fornecida externamente.

**Precisa ser verificada fisicamente.**

### GND

Os GNDs do LTC eram ligados ao GND comum da instrumentação.

Qual dos vários terminais GND foi efetivamente utilizado:

**NÃO DOCUMENTADO.**

---

# 6.3 Configuração B — SPI 32/19/23

Configuração posterior:

```text
LTC CLK  ───── GPIO32
LTC DO   ───── GPIO19
LTC CS   ───── GPIO23
LTC VIN1 ───── LM324 p7
```

Também havia registro de:

```text
divisor DO = 10k / 18k
VREF ≈ 4,096 V
VCC ≈ 4,7 V
```

Resultado:

```text
RAW    = 0x0
SIG    = 0
EXR    = 0
DATA24 = 0
V      = 0
```

Essa configuração **não foi validada**.

---

# 6.4 Qual configuração funcionou?

A:

```text
CLK = 18
DO  = 19
CS  = 5
```

é a configuração associada à fase que chegou a produzir:

- frames não nulos;
- valores aproximadamente 1,477–1,482 V;
- leitura próxima ao multímetro em outro teste;
- dispersão do LTC muito inferior à do ADS em um experimento.

Isso não significa que a escala estivesse perfeitamente calibrada, mas é a melhor configuração histórica para referência.

---

# 7. Inventário de resistores

| Valor | Terminal 1 | Terminal 2 | Função | Versão | Estado |
|---:|---|---|---|---|---|
| 10 kΩ | 3V3 | LM324 p3 | divisor VREF | final | MANTIDO |
| ~4,6 kΩ | LM324 p3 | GND | divisor VREF | final | MANTIDO |
| 100 Ω | LM324 p7 | LM324 p6 | Rf TIA | final SIICUSP | MANTIDO |
| ~1 kΩ | LM324 p8 | LM324 p12 | acoplamento controle→buffer | final | MANTIDO |
| 1 MΩ | LM324 p6 | p7 | Rf TIA | versão inicial 27/08 | REMOVIDO/substituído |
| 100 kΩ | p6 | p7 | Rf histórico | fase LTC | REMOVIDO posteriormente |
| 10 kΩ | p6 | p7 | Rf | validações posteriores/Na-ion | histórico |
| 1 kΩ | p6 | p7 | Rf | debugging célula | histórico |
| 1 MΩ | p8 | nó X | componente série do dummy | 27/08 | dummy histórico |
| 1 MΩ | X | p6 | ramo dummy | 27/08 | dummy histórico |
| 100 nF | X | p6 | paralelo ao ramo dummy | 27/08 | dummy histórico |
| 2×100 kΩ | um em cada ramo da célula Na-ion | célula/interface | limitação de corrente | ensaio Na-ion | histórico |
| ~1 MΩ série | interface | pilha AAA | proteção | ensaio AAA | histórico |
| 10 kΩ/18 kΩ | LTC DO | GPIO19/GND | divisor lógico | LTC histórico | não final |

### Observação crítica

Os **dois 100 kΩ de proteção** pertencem ao ensaio protegido da célula Na-ion, não devem ser automaticamente colocados na célula Mg–C final.

O hardware de SIICUSP já tinha evoluído para:

```text
Rf = 100 Ω
```



---

# 8. Alimentação, GND e barramentos

## 8.1 ESP32

Forma exata de alimentação final:

**NÃO DOCUMENTADO em netlist.**

Sabemos que houve uso de USB para programação/comunicação.

Também houve problema de brownout/interferência e posteriormente foi implementada alimentação dedicada/separação da cadeia analógica.

## 8.2 LM324

Final:

```text
p4  → alimentação positiva ≈4,5 V
p11 → GND
```

Aproximadamente:

\[
V_{LM324}\approx4,5V
\]



## 8.3 MCP4725

Historicamente validado em:

```text
3,3 V
```

## 8.4 ADS1115 e INA219

Compartilhavam GND e I²C com o ESP32.

Tensão exata VDD final:

**NÃO DOCUMENTADA com segurança.**

## 8.5 LTC

Uma versão registrou:

```text
VCC ~4,7 V
VREF usado ~4,096 V
```

Origem dos dois:

**NÃO DOCUMENTADA.**

## 8.6 Barramentos da protoboard

Foi encontrado um problema real:

- os rails não eram contínuos;
- algumas seções estavam eletricamente separadas;
- foram adicionados jumpers para unir os barramentos.

Posição física desses jumpers:

**NÃO DOCUMENTADA.**

## 8.7 USB

Foi observado que a alimentação/USB influenciava a cadeia.

Depois foi implementada separação/desacoplamento.

Esquema físico exato da separação:

**NÃO DOCUMENTADO.**

## 8.8 Capacitores

Confirmado historicamente:

```text
100 nF entre X e p6
```

apenas no dummy RC inicial.

Capacitores de desacoplamento do LM324/ADS/MCP/LTC na versão final:

**NÃO DOCUMENTADOS.**

---

# 9. Conexão com as células

## 9.1 Dummy de 27/08

Topologia validada:

```text
LM324 p8
   │
  1 MΩ
   │
   X ─────────────→ LM324 p9
   │
   ├── 1 MΩ ───┐
   │            │
   └── 100 nF ─┤
                │
             LM324 p6 / TIA
```

O ADS monitorava:

```text
A0 = X
A1 = TIA
```

---

# 9.2 Célula Na-ion histórica

Dois terminais.

Foram utilizados:

```text
Rprot = 100 kΩ em cada ramo
```

totalizando forte limitação externa de corrente.

Isso pertence à etapa de validação e não à configuração final Mg–C.

---

# 9.3 Célula Mg–ar / Mg–C do SIICUSP

Célula de **dois terminais**, não de três eletrodos.

Na montagem final:

```text
X = potencial aplicado/buffer
WE = retorno para nó inversor do TIA
```

Logo o circuito enxerga a célula entre os nós:

```text
X ↔ elemento externo ↔ WE
```

O outro terminal não é um RE independente.

Não havia separação física RE/CE/WE como em potenciostato eletroquímico de três eletrodos.

A célula tinha:

- Mg;
- carbono;
- coletor;
- eletrólito NaCl;
- separador.



Os contatos finais foram feitos com jacarés, que apresentaram comportamento melhor que jumpers.

### Polaridade física Mg ↔ X ou WE

O histórico preservado não contém uma declaração única e inequívoca do tipo:

```text
Mg = X
carbono = WE
```

válida para todas as corridas finais.

Portanto:

**confirmar fisicamente antes de reconectar qualquer célula.**

---

# 9.4 Célula futura Mg–C/Al

Não faz parte deste circuito.

Não misturar com:

- Na₂SO₄;
- DPS-150;
- INA228;
- INA240;
- relé;
- intertravamento.

---

# 10. Diagramas ASCII

## 10.1 Potenciostato final — somente conexões documentadas/inferidas marcadas

```text
                         ESP32 WROOM-32D
                    ┌──────────────────────┐
GPIO21 SDA ─────────┼──── I²C SDA ─────────┼──────────────┐
GPIO22 SCL ─────────┼──── I²C SCL ─────────┼──────────────┤
                    └──────────────────────┘              │
                                                         │
                     ┌───────────┐                       │
                 ┌──→│ MCP4725   │←──────────────────────┘
                 │   │ 0x62      │
          3V3 ───┤   │ VCC       │
          GND ───┤   │ GND       │
GPIO21 ──────────┤   │ SDA       │
GPIO22 ──────────┤   │ SCL       │
                 │   │ OUT ─────────────── LM324 p10
                 │   └───────────┘
                 │
                 │
                 │                  LM324
                 │
                 │       AMP1 — VREF BUFFER
                 │
3V3 ──10k──┬──────────── p3(+)
           │
         ~4,6k
           │
          GND
                 p2(−) ← p1 [INFERIDO]
                 p1 OUT ──────────────── p5

                        AMP2 — TIA
                  p5(+) ← VREF/p1
                  p6(−) = WE ───────────── ADS A0
                    │
                    ├──── Rf 100Ω ─────┐
                    │                   │
                    │                 p7 OUT = TIA
                    │                   │
                    │                   └──── ADS A3
                    │
                    │
                    └──── terminal da célula

                       AMP3 — CONTROL
MCP OUT ─────────────── p10(+)
X/p14 ────────────────→ p9(−) [INFERIDO NO FINAL]
                        p8 OUT
                          │
                         ~1k
                          │
                       p12(+)

                       AMP4 — BUFFER X
                       p13(−) ←──────── p14
                                        │
                       p14 OUT = X ──────┼──── ADS A2
                                        │
                                        └──── terminal da célula

ADS A1 ─────────────────────── LM324 p10


                   ┌─────────────┐
GPIO21 SDA ───────→│ ADS1115     │
GPIO22 SCL ───────→│ 0x48        │
                   │ A0 ← WE/p6  │
                   │ A1 ← p10    │
                   │ A2 ← X/p14  │
                   │ A3 ← TIA/p7 │
                   └─────────────┘


                   ┌─────────────┐
GPIO21 SDA ───────→│ INA219      │
GPIO22 SCL ───────→│ 0x40        │
                   │ VIN+ ?      │
                   │ VIN− ?      │
                   └─────────────┘
                    posição exata em série:
                    NÃO DOCUMENTADA


        X/p14 ─────── [ CÉLULA / ELEMENTO EXTERNO ] ─────── WE/p6
```

---

## 10.2 LTC2400 — melhor tentativa histórica

```text
                       ESP32
                  ┌─────────────┐
GPIO18 ───────────┤ CLK         │
GPIO19 ←──────────┤ DATA IN     │
GPIO5  ───────────┤ CS          │
                  └─────────────┘
      ▲
      │
      │          divisor lógico
      │        10k / 18k
      │            │
      │            ▼
                  DO12
               ┌──────────────┐
GND comum ─────┤ GND          │
GPIO18 ────────┤ CLK          │
GPIO19 ←divisor┤ DO12         │
               │ NC           │
GPIO5 ─────────┤ SS10         │
~4,7 V (?) ────┤ VCC          │
GND comum ─────┤ GND          │
? ─────────────┤ V+           │ NÃO DOCUMENTADO
? ─────────────┤ VIN2         │ NÃO DOCUMENTADO
LM324 p7 ──────┤ VIN1         │
GND comum ─────┤ GND          │
               └──────────────┘

LM324 p7/TIA ────────────── ADS TIA
      │
      └──────────────────── LTC VIN1
```

Não há resistor série nem RC documentado entre p7 e VIN1.

---

# 11. Estado provável da protoboard após o SIICUSP

## Certamente pertencentes ao circuito funcional

```text
ESP32
MCP4725
ADS1115
LM324
INA219 no I²C
Rf 100Ω p6↔p7
p8→~1k→p12
p13↔p14
p1↔p5
divisor 10k/~4,6k em p3
MCP OUT→p10
ADS:
 A0→p6
 A1→p10
 A2→p14
 A3→p7
```



## Removido da configuração final

```text
LTC VIN1 → p7
LTC SPI ativo
Rf antigos 1M/100k/10k/1k
dummy RC
resistores 1M do dummy
```

## Incerto

- p2↔p1 na montagem atual;
- p9↔X/p14 atual;
- posição exata do INA219 VIN+/VIN−;
- VDD real dos módulos;
- fios de alimentação do LTC ainda fisicamente presentes ou removidos;
- posição dos jumpers dos rails;
- capacitores de desacoplamento;
- polaridade atual dos jacarés;
- qualquer fio de GPIO5/18/19/23/32 ainda deixado solto na protoboard.

## Coordenadas da protoboard

**NÃO RECUPERADAS.**

Não há no histórico disponível um mapa do tipo A1/B1/C1 da montagem do potenciostato.

---

# 12. Tabela consolidada de conexões

| ID | Origem | Pino origem | Destino | Pino destino | Valor | Estado | Confiança |
|---|---|---|---|---|---|---|---|
| 1 | ESP32 | GPIO21 | MCP4725 | SDA | — | final | CONFIRMADO POR TESTE |
| 2 | ESP32 | GPIO22 | MCP4725 | SCL | — | final | CONFIRMADO POR TESTE |
| 3 | ESP32 | GPIO21 | ADS1115 | SDA | — | final | CONFIRMADO POR TESTE |
| 4 | ESP32 | GPIO22 | ADS1115 | SCL | — | final | CONFIRMADO POR TESTE |
| 5 | ESP32 | GPIO21 | INA219 | SDA | — | final | CONFIRMADO POR TESTE |
| 6 | ESP32 | GPIO22 | INA219 | SCL | — | final | CONFIRMADO POR TESTE |
| 7 | MCP4725 | OUT | LM324 | p10 | fio | final | CONFIRMADO POR TESTE |
| 8 | 3V3 | — | LM324 | p3 | 10 kΩ | final | REGISTRADO |
| 9 | LM324 | p3 | GND | — | ~4,6 kΩ | final | REGISTRADO |
| 10 | LM324 | p1 | LM324 | p5 | jumper | final | REGISTRADO |
| 11 | LM324 | p1 | LM324 | p2 | — | provável | INFERIDO |
| 12 | LM324 | p6 | LM324 | p7 | 100 Ω | final | CONFIRMADO |
| 13 | LM324 | p6 | ADS1115 | A0 | fio | final | CONFIRMADO |
| 14 | LM324 | p10 | ADS1115 | A1 | fio | final | CONFIRMADO |
| 15 | LM324 | p14 | ADS1115 | A2 | fio | final | CONFIRMADO |
| 16 | LM324 | p7 | ADS1115 | A3 | fio | final | CONFIRMADO |
| 17 | LM324 | p8 | LM324 | p12 | ~1 kΩ | final | REGISTRADO |
| 18 | LM324 | p13 | LM324 | p14 | jumper | final | REGISTRADO |
| 19 | LM324 | p14/X | LM324 | p9 | fio | final provável | INFERIDO |
| 20 | LM324 | p4 | fonte + | — | ~4,5 V | final | REGISTRADO |
| 21 | LM324 | p11 | GND | — | 0 V | final | REGISTRADO |
| 22 | LTC2400 | CLK | ESP32 | GPIO18 | fio | LTC A | REGISTRADO |
| 23 | LTC2400 | DO12 | ESP32 | GPIO19 | 10k/18k divider | LTC A | REGISTRADO |
| 24 | LTC2400 | SS10 | ESP32 | GPIO5 | fio | LTC A | REGISTRADO |
| 25 | LM324 | p7 | LTC2400 | VIN1 | fio direto | LTC A | CONFIRMADO HISTÓRICO |
| 26 | LTC2400 | CLK | ESP32 | GPIO32 | fio | LTC B | REGISTRADO |
| 27 | LTC2400 | DO12 | ESP32 | GPIO19 | divider | LTC B | REGISTRADO |
| 28 | LTC2400 | SS10 | ESP32 | GPIO23 | fio | LTC B | REGISTRADO |
| 29 | LTC2400 | VIN2 | ? | ? | — | histórico | NÃO DOCUMENTADO |
| 30 | LTC2400 | V+ | ? | ? | — | histórico | NÃO DOCUMENTADO |
| 31 | LTC2400 | VCC | alimentação | ? | ~4,7 V histórico | histórico | REGISTRADO, origem incerta |
| 32 | LTC2400 | GND | GND comum | — | — | histórico | REGISTRADO |
| 33 | INA219 | VIN+ | circuito de potência | ? | — | histórico | NÃO DOCUMENTADO |
| 34 | INA219 | VIN− | circuito de potência | ? | — | histórico | NÃO DOCUMENTADO |
| 35 | X/p14 | célula | terminal 1 | — | — | final | REGISTRADO funcionalmente |
| 36 | célula | terminal 2 | WE/p6 | — | — | final | REGISTRADO funcionalmente |

---

# 13. Respostas objetivas para retomada

## 1. Configuração física mais recente comprovadamente funcional

```text
ESP32 WROOM-32D

GPIO21 SDA
GPIO22 SCL

MCP4725 0x62
ADS1115 0x48
INA219  0x40

LM324:
p3 ≈ 1,05 V
p6 = WE
p7 = TIA
p10 = MCP OUT
p14 = X

Rf p6↔p7 = 100Ω
p8→~1k→p12
p13↔p14
p1↔p5

ADS:
A0=p6
A1=p10
A2=p14
A3=p7
```



## 2. Ligações do LTC que vale recuperar

A configuração histórica mais promissora:

```text
CLK → GPIO18
DO → GPIO19 via divisor
CS → GPIO5
VIN1 → inicialmente NÃO conectar ao p7
GND → GND comum
```

VCC/V+/VIN2 precisam ser reconstruídos primeiro por fotografia/medição.

## 3. GPIOs disponíveis sem interferir no circuito final conhecido

Historicamente livres após retirada do LTC:

```text
5
18
19
23
32
```

Dos quais o conjunto preferível para reproduzir a configuração antiga é:

```text
18 / 19 / 5
```

## 4. Tensões a medir antes do LTC

Obrigatoriamente:

```text
3V3 ESP32
LM324 p4
LM324 p11
LM324 p3
LM324 p1
LM324 p5
LM324 p6
LM324 p7
LM324 p8
LM324 p9
LM324 p10
LM324 p12
LM324 p14
MCP OUT
ADS A0/A1/A2/A3
LTC VCC
LTC V+
LTC VIN1
LTC VIN2
```

E continuidade:

```text
p1↔p2 ?
p1↔p5
p9↔p14/X ?
p13↔p14
p6↔100Ω↔p7
p8↔1k↔p12
```

## 5. Ligações que precisam de fotografia

Prioridade máxima:

- módulo LTC frente;
- módulo LTC verso;
- VCC;
- V+;
- VIN1;
- VIN2;
- três GND;
- DO12;
- SS10;
- divisor 10k/18k;
- p1/p2/p3 do LM324;
- p8/p9/p10;
- p12/p13/p14;
- INA219 VIN+/VIN−;
- rails de alimentação;
- jumpers que unem barramentos.

## 6. Conflito conhecido

Não existe conflito entre:

```text
GPIO18/19/5
```

e o I²C final GPIO21/22.

O conflito histórico real foi de **SPI/fiação**, inclusive ausência de clock chegando ao LTC.

Também houve uma falha antiga em que p10 do LM324 foi aterrado acidentalmente; p10 deve permanecer ligado ao MCP4725, não ao GND.

## 7. Configuração LTC que realmente chegou a funcionar

Melhor evidência:

```text
CLK = GPIO18
DO  = GPIO19
CS  = GPIO5
VIN1 = p7/TIA
```

Essa configuração produziu frames não nulos e leituras plausíveis.

A versão:

```text
CLK32 / DO19 / CS23
```

não chegou a funcionar corretamente.

## 8. O que ainda não foi recuperado

Continuam faltando:

- número físico dos headers do ESP32;
- mapa completo dos 38 pinos;
- coordenadas de protoboard;
- p1↔p2 final confirmado;
- p9↔X final confirmado;
- VDD final exato do ADS/INA;
- posição de VIN+/VIN− do INA219;
- topologia exata do divisor 10k/18k;
- função real dos números em `DO12` e `SS10`;
- conexão de VIN2;
- conexão de V+;
- origem real da referência 4,096 V;
- origem da alimentação ~4,7 V do LTC;
- capacitor(es) de desacoplamento final;
- posição dos jumpers dos rails;
- polaridade física exata dos jacarés na célula final.

---

# REGRA PARA O PRÓXIMO CHAT

Antes de alterar qualquer fio:

**MANTER:**

```text
MCP OUT→p10
ADS A0→p6
ADS A1→p10
ADS A2→p14
ADS A3→p7
Rf 100Ω p6↔p7
p8→1k→p12
p13↔p14
p1↔p5
divisor de p3
I²C 21/22
```

**NÃO REMOVER nada ainda.**

**NÃO ADICIONAR LTC→p7 ainda.**

Primeiro:

1. fotografar a montagem;
2. medir continuidade;
3. confirmar baseline funcional;
4. identificar eletricamente o breakout LTC;
5. fazer LTC isolado;
6. somente então conectar VIN1 ao TIA e comparar p7 antes/depois.

Esse é o mapa elétrico mais completo que o histórico atualmente permite sem inventar conexões.
