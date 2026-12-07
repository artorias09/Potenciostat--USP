# HANDOFF — POTENCIOSTATO / PÓS-SIICUSP / ESTADO ATUAL

## 1. Objetivo geral do projeto

O potenciostato não é o fim do trabalho; ele é a ferramenta experimental para comparar materiais carbonosos derivados de bambu.

Objetivo científico principal:

- avaliar carbono de *Bambusa tuldoides* tratado termicamente;
- comparar resposta elétrica/eletroquímica entre diferentes temperaturas de pirólise;
- no longo prazo, estudar aplicação em eletrodos de baterias, especialmente Na-ion.

O sistema já foi usado para comparação em célula experimental Mg–ar/Mg–C em eletrólito aquoso.

---

# 2. Arquitetura do potenciostato realmente construída e usada

## Componentes principais

- ESP32 NodeMCU / WROOM-32D, 38 pinos
- MCP4725 DAC
- ADS1115 ADC
- LM324
- INA219 como leitura auxiliar de corrente
- LTC2400 presente, mas **não integrado na configuração final**
- TIA com LM324
- fonte dedicada / desacoplamento de USB implementados antes do SIICUSP
- agora chegou a **FNIRSI DPS-150**, ainda não integrada ao circuito usado no SIICUSP

## I²C

- SDA = GPIO 21
- SCL = GPIO 22

Endereços:

- MCP4725 = `0x62`
- ADS1115 = `0x48`
- INA219 = `0x40`

ADS1115:

- usado com `GAIN_ONE`
- escala usada no código: \~\`0.125 mV/LSB\`

INA219:

- configuração usada:\
  `setCalibration_16V_400mA()`

---

# 3. LM324 — pinagem usada

LM324 DIP:

- p1 = OUT1
- p2 = IN1−
- p3 = IN1+
- p4 = V+
- p5 = IN2+
- p6 = IN2−
- p7 = OUT2
- p8 = OUT3
- p9 = IN3−
- p10 = IN3+
- p11 = V−
- p12 = IN4+
- p13 = IN4−
- p14 = OUT4

## Ligações importantes já usadas

- MCP4725 OUT → LM324 p10
- X = LM324 p14
- WE = LM324 p6
- TIA OUT = LM324 p7
- p13 ↔ p14 = feedback direto do buffer final
- p1 ↔ p5 = jumper/reference buffer
- p8 ↔ p12 ≈ 1 kΩ

## Referência virtual

Divisor:

`3V3 -> 10 kΩ -> p3 -> ~4,6 kΩ -> GND`

Resultado:

- p3 ≈ 1,04–1,05 V

---

# 4. Mapeamento final do ADS1115

Configuração validada antes do SIICUSP:

- A0 = WE / LM324 p6
- A1 = p10 / nó de controle
- A2 = X / LM324 p14
- A3 = TIA / LM324 p7

Relações usadas:

\\[ E = X - WE \\]\\[ I = \frac{WE-TIA}{R_f} \\]

---

# 5. Rf final usado no protocolo comparativo

## Estado final

**Rf real = 100 Ω entre p6 e p7**

Essa foi uma mudança crítica.

Valores testados ao longo do desenvolvimento:

- 1 MΩ
- 100 kΩ
- 10 kΩ
- 1 kΩ
- 100 Ω

Problema:

- ganhos maiores saturavam o TIA nas células reais.

Com 1 kΩ ainda houve perda de malha em alguns pontos.

Com **100 Ω**, o sistema passou a suportar a faixa de corrente real sem saturar.

---

# 6. Estado dos resistores / nós relevantes

- p6 ↔ p7 = 100 Ω
- p8 ↔ p12 ≈ 1 kΩ
- p13 ↔ p14 direto
- p3 ≈ 1,05 V
- LM324 alimentado em aproximadamente 4,5 V na montagem anterior

---

# 7. LTC2400

O LTC2400 existe fisicamente.

Tentativa anterior:

- VIN1 ligado diretamente a p7/TIA.

Problema:

- introduziu carregamento no nó.

Decisão:

- **não usar diretamente**
- somente voltar a testar futuramente com buffer de alta impedância

Não faz parte da configuração atual validada.

---

# 8. INA219

Foi adicionado como leitura auxiliar.

Uso real:

- monitor de corrente grosseiro / segurança / tendência.

Limitação:

- não foi adequado como instrumento principal para corrente na faixa de dezenas de µA.

Valores típicos vistos:

- `0.0`
- `-0.1 mA`

Ou seja:

- resolução insuficiente para substituir o TIA na faixa usada.

O TIA + ADS1115 permaneceu como leitura principal.

---

# 9. Protocolo comparativo validado

Depois de vários testes, o protocolo que ficou validado foi:

- `DAC_MIN = 3046`
- `DAC_CENTER = 3055`
- `DAC_MAX = 3064`
- 2 ciclos
- step delay nominal no firmware = 300 ms
- ramos:
  - DESC
  - ASC
  - RET

Hardware:

- Rf = 100 Ω
- A0 = WE
- A1 = p10
- A2 = X
- A3 = TIA

O código fazia médias de múltiplas leituras por canal.

---

# 10. Proteções usadas no protocolo

Limites aproximados:

- TIA: 0,15–3,0 V
- WE: \~0,70–1,35 V
- \\(|p10-X|\leq 15\\) mV
- \\(|I|\leq 2\\) mA

Se qualquer limite fosse violado:

- ensaio abortava

Isso foi importante para detectar perda de malha.

---

# 11. OCV e DAC — aprendizado importante

Foi tentado inicialmente:

`OCV medido -> calcular DAC_CENTER`

Isso **não funcionou de forma universal**.

Exemplo:

- célula podia ter OCV \~1,35 V
- mas sob controle do potenciostato a região operacional ficava em outro valor

Conclusão:

**OCV != potencial operacional sob controle**

Por isso:

- abandonamos auto-centering baseado diretamente em OCV
- fixamos protocolo instrumental igual para todas as células

Isso melhora comparabilidade.

---

# 12. Teste estático que validou a região de operação

Teste com:

- DAC 3050
- 3055
- 3060

Resultado:

- E \~0,995–1,007 V em uma das células
- correntes da ordem de dezenas de µA
- erro p10−X geralmente poucos mV
- sem saturação

Foi daí que ficou definido:

**DAC_CENTER = 3055**

---

# 13. Célula usada no SIICUSP

Importante:

**não era Na-ion**

Foi uma célula experimental de dois eletrodos do tipo Mg–ar / Mg–C.

Configuração prática:

- eletrodo negativo: Mg
- região positiva: carbono
- coletor metálico
- eletrólito aquoso de NaCl
- separador poroso

Na montagem final padronizada:

- 0,18 g de material por célula
- uma camada de filtro de café marrom
- mesma área e compressão
- solução:
  - 20,0 mL de água destilada
  - 0,80 g de sal iodado
- 5 gotas por célula
- mesmos contatos
- jacarés melhores na repetição final
- tempo de estabilização de aproximadamente 5 min para OCV

---

# 14. Condições comparadas

Foram usadas:

- Referência
- 250 °C
- 400 °C
- 800 °C
- 900 °C

Todas rodadas com o mesmo protocolo comparativo.

---

# 15. Resultados finais usados no pôster

## Referência

- E médio ≈ 1174 mV
- I média ≈ 58,7 µA
- E/I ≈ 20,4 kΩ

## 250 °C

- E médio ≈ 1175 mV
- I média ≈ 78,7 µA
- E/I ≈ 14,9 kΩ

## 400 °C

- E médio ≈ 1184 mV
- I média ≈ 77,3 µA
- E/I ≈ 15,3 kΩ

## 800 °C

- E médio ≈ 1212 mV
- I média ≈ 88,5 µA
- E/I ≈ 13,7 kΩ

## 900 °C

- E médio ≈ 1237 mV
- I média ≈ 94,0 µA
- E/I ≈ 13,2 kΩ

---

# 16. Interpretação correta desses resultados

Sustentado pelos dados:

- temperatura de pirólise altera a resposta da célula;
- 800 e 900 °C apresentaram maiores valores médios de E e I na janela usada;
- 250 e 400 °C ficaram mais próximas entre si;
- referência apresentou menor corrente;
- E/I caiu nas temperaturas maiores.

Não afirmar:

- “900 °C é definitivamente melhor”
- “maior capacidade”
- “maior eficiência coulômbica”
- “inserção de Na+”
- “melhor ânodo Na-ion”
- “E/I = resistência do carbono”

E/I foi tratado somente como:

**métrica DC aparente da resposta da célula**

---

# 17. Tratamento estatístico das curvas

Método usado nas curvas finais:

- preservar dados brutos
- separar ramos
- tratamento robusto de outliers locais
- agregação entre ciclos por DAC
- uso de mediana/média
- smoothing leve de 3 pontos

Kernel aproximado:

\\[ [0.25,\ 0.50,\ 0.25] \\]

Mesmo tratamento aplicado às condições comparadas.

---

# 18. Impedância do bambu

Resultado importante anterior:

- 400 °C ≈ 200 kΩ
- 800 °C ≈ 1,5 kΩ

Redução:

\~133×

Interpretação:

- maior temperatura → material muito mais condutivo

Mas:

- isso não prova sozinho desempenho de bateria

---

# 19. Validação do instrumento antes das células de bambu

## Dummy resistivo

Usado resistor de aproximadamente:

**9,99 kΩ**

Resposta:

- praticamente linear
- R² \~0,9996–0,9999 dependendo da versão/análise

Demonstrava:

- linearidade
- repetibilidade
- operação da cadeia analógica

Não demonstrava:

- calibração metrológica formal

---

# 20. Célula comercial Na-ion

Antes dos experimentos com bambu:

- célula comercial Na-ion foi usada como validação funcional
- tensão interna \~2,10 V
- resistência medida externamente \~145–148 mΩ
- ensaios de pequena perturbação
- curvas repetíveis
- sem picos redox resolvidos na janela estreita

Objetivo:

- provar que o instrumento operava em uma célula eletroquímica real

Não era resultado do material de bambu.

---

# 21. Problemas reais que já resolvemos

## Saturação do TIA

Resolvido reduzindo Rf até 100 Ω.

## Brownout / alimentação USB

Foi identificado que alimentação via USB influenciava a cadeia analógica.

Foi implementada:

- alimentação dedicada
- separação/desacoplamento da comunicação USB

## Rails da protoboard

Houve descontinuidade entre partes dos barramentos.\
Foi corrigida com jumpers.

## Polaridade da célula

Houve pelo menos uma tentativa com polaridade suspeita/invertida durante debugging.\
Foi identificada pelo comportamento da corrente/potencial.

## p10−X grande

Usado como indicador de perda de malha.\
Se ultrapassasse \~15 mV:

- abort

## Auto-centering

Tentativa descartada porque OCV não mapeava universalmente para DAC.

## Contato ruim

Jumper foi substituído por jacarés melhores.\
Isso melhorou repetibilidade.

---

# 22. Estado atual depois do SIICUSP

Agora chegou:

**FNIRSI DPS-150**

Ela ainda **não está integrada à arquitetura usada para gerar os dados do SIICUSP**.

Professor propôs uma nova evolução do projeto.

---

# 23. Nova arquitetura proposta pelo professor — NÃO construída ainda

Projeto futuro:

- FNIRSI DPS-150 como fonte de excitação
- célula Mg–C/Al
- eletrólito Na₂SO₄
- ESP32-S3
- INA228
- ADS1115
- shunt
- proteção analógica
- bloqueio reverso
- relé fail-safe
- E-stop
- aquisição de tensão, corrente e temperatura

Essa arquitetura é **posterior** ao SIICUSP.

Não misturar com o potenciostato antigo.

---

# 24. Célula nova proposta

Professor definiu inicialmente:

- Mg negativo
- carbono sobre Al positivo
- Na₂SO₄ aquoso
- área exposta Mg = 1 cm²
- concentração Na₂SO₄ = 0,5 mol/L
- volume final = 50 mL

Massa de Na₂SO₄ anidro para 50 mL:

\\[ m=3,551\ g \\]

Al deve ficar isolado do eletrólito:

- somente carbono exposto

---

# 25. Nova faixa de corrente proposta

Nova arquitetura pretende:

- operação normal: até 2 mA
- trip eletrônico: ±5 mA
- medição: ±10 mA

Resistor limitador inicialmente proposto:

- 1 kΩ / 1 W

Shunt proposto:

- 10 Ω
- 0,1%
- 0,25 W
- idealmente Kelvin

---

# 26. INA228 — proposto

Professor propôs INA228 para corrente.

Com shunt 10 Ω:

- 10 µA → 0,1 mV
- 100 µA → 1 mV
- 500 µA → 5 mV
- 1 mA → 10 mV
- 2 mA → 20 mV
- 5 mA → 50 mV
- 10 mA → 100 mV

Faixa ±163,84 mV comporta ±10 mA.

Ainda não montado.

---

# 27. Proteção futura proposta

Ainda precisa fechar:

- bloqueio de corrente reversa
- INA240A1
- comparadores de precisão
- referência 2,5 V
- latch de falha
- relé bipolar
- fusível
- NTC
- botão de emergência
- alimentação isolada
- proteção do ADC
- relação de terras entre DPS / USB / ESP

Nada disso deve ser considerado já validado.

---

# 28. Filosofia de segurança futura

Proposta:

\\[ ENABLE= POWER\\\_OK \land CURRENT\\\_OK \land VOLTAGE\\\_OK \land TEMP\\\_OK \land E\\\_STOP\\\_OK \\]

Falha:

- circuito deve abrir
- rearme manual

ESP32 não pode ser o único sistema de proteção.

---

# 29. Sequência recomendada daqui pra frente

Com a DPS-150 nova, **não ligar direto na célula imediatamente**.

Ordem ideal:

1. caracterizar DPS-150
2. testar polaridade/saída/grounding
3. confirmar relação DPS− / USB / terra
4. montar carga resistiva
5. integrar resistor limitador
6. testar medição com ADS/INA
7. testar corrente reversa
8. implementar proteção
9. só então testar nova célula química
10. medir OCV com DPS eletricamente desconectada
11. depois aplicar polarização controlada

---

# 30. O que ainda está em aberto

## Potenciostato antigo

- repetir dummy 9,99 kΩ com hardware final de 100 Ω seria desejável
- caracterizar piso de ruído
- calibração absoluta de corrente ainda incompleta
- LTC2400 ainda não integrado
- INA219 continua auxiliar apenas

## Comparação de bambu

- réplicas
- melhorar controle de volume do eletrólito
- repetir OCV pré/pós
- maior padronização mecânica
- EIS/carga-descarga futuramente

## Arquitetura nova DPS-150

- praticamente toda a parte de potência/proteção precisa ser construída e validada

---

# 31. Instruções importantes para o novo chat

Quando orientar montagem:

- dizer explicitamente **REMOVER**
- dizer explicitamente **ADICIONAR**
- dizer explicitamente **MANTER**
- não assumir que ligação antiga foi retirada
- não mudar hardware abruptamente
- congelar configuração validada antes de alterações maiores
- se código for necessário, enviar **código completo**, não patch
- priorizar diagnóstico por software quando possível
- usar multímetro quando fisicamente necessário
- não confundir protótipo SIICUSP com arquitetura DPS-150 futura

---

## Em uma frase: onde paramos?

**O potenciostato antigo está funcional e já gerou os dados do SIICUSP; agora começa uma segunda fase, em que a DPS-150 será integrada a uma arquitetura mais robusta, protegida e voltada a uma célula Mg–C/Al com Na₂SO₄.**
