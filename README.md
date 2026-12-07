# ESP32 Low-Cost Potentiostat | EEL-USP

**Kelvin Thiago de Oliveira — Engenharia Física, EEL-USP**

Instrumentação eletroquímica de baixo custo desenvolvida para caracterização experimental de materiais carbonosos derivados de Bambusa tuldoides, no contexto de pesquisa sobre baterias de íons de sódio.

## Arquitetura

ESP32, DAC MCP4725, ADC ADS1115, amplificadores LM324 e conversor transimpedância (TIA). INA219 utilizado como monitor auxiliar; LTC2400 investigado experimentalmente, sem integração final consolidada.

## Estrutura

- [Firmware de voltametria em dummy cell](firmware/historical/dummy_cv/dummy_cv.ino)
- [Firmware de calibração do DAC](firmware/historical/dac_calibration/dac_calibration.ino)
- [Mapa elétrico](docs/electrical_map.md)
- [Histórico técnico](docs/technical_handoff.md)
- [Estado pós-SIICUSP](docs/post_siicusp.md)

## Configuração experimental documentada

Na configuração comparativa final, Rf = 100 ohms; ADS A0 = WE, A1 = p10, A2 = X, A3 = TIA. E = X - WE; I = (WE - TIA)/Rf. O protocolo registrado empregou DAC_MIN 3046, DAC_CENTER 3055, DAC_MAX 3064, dois ciclos e intervalo nominal de 300 ms por passo.

Os sketches históricos empregam outras configurações, inclusive Rf de 103 kΩ; não devem ser confundidos com o firmware final, cujo código integral não foi recuperado.

## Uso e limitações

Arduino IDE com suporte ESP32, bibliotecas Adafruit MCP4725 e ADS1X15. Verifique pinagem, alimentação, referências, resistores e limites antes de energizar; teste inicialmente com dummy cell. Não houve nova compilação ou validação em hardware nesta publicação. Documentação histórica contém hipóteses e registros de etapas distintas; não representa certificação metrológica nem projeto pronto para produção. Não utilizar em células reais sem validação e proteção independentes.
