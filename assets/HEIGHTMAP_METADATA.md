# Heightmap da Covilhã / Serra da Estrela

## Estado da fonte

O conjunto prioritário indicado foi o MDT da Direção-Geral do Território (DGT),
disponível no Centro de Dados da DGT. O acesso directo ao portal requer registo
e autenticação, pelo que não foi utilizado nesta preparação sem credenciais
fornecidas pelo utilizador.

Foi utilizada uma alternativa pública real do **Mapzen Terrain Tiles**: o tile
`N40W008` no formato **Skadi HGT**, que cobre a Covilhã e a Serra da Estrela.
O tile foi obtido através do endpoint público AWS do dataset:

<https://s3.amazonaws.com/elevation-tiles-prod/skadi/N40/N40W008.hgt.gz>

O ficheiro local confirma a proveniência do dataset Mapzen Terrain Tiles e o
formato Skadi HGT. A fonte altimétrica original específica usada internamente
na composição deste tile não foi confirmada a partir do ficheiro local, pelo
que não é identificada como SRTM, Copernicus ou outra fonte específica.

Atribuição necessária: **© Mapzen, OpenStreetMap, and others**.

## Região seleccionada

Foi seleccionada uma área aproximadamente centrada na Covilhã e abrangendo a
vertente sul da Serra da Estrela:

- Latitude: `40.15` a `40.40` graus norte;
- Longitude: `-7.66` a `-7.34` graus;
- Tile de origem: `N40W008`;
- Referência espacial do HGT: coordenadas geográficas WGS84, conforme a
  convenção Skadi/Mapzen.

## Estatísticas

- Resolução de saída: `257 × 257` píxeis;
- Formato: PNG, 8 bits, escala de cinzentos, sem interlace;
- Altitude mínima na região: `375 m`;
- Altitude máxima na região: `1993 m`;
- Amostras válidas utilizadas: `66049` (`257 × 257`).

## Transformações realizadas

1. Descompressão do ficheiro `N40W008.hgt.gz` para o formato HGT;
2. Leitura dos valores assinados de 16 bits em big-endian;
3. Amostragem da caixa geográfica seleccionada numa grelha regular de
   `257 × 257` pontos;
4. Conversão linear dos valores de altitude para tons de cinzento:

   `cinzento = round((altitude - 375) * 255 / (1993 - 375))`

5. Escrita do resultado em `assets/processed/heightmap_covilha_257.png`.

Assim, os tons escuros representam altitudes menores e os tons claros
representam altitudes maiores. As altitudes originais não são guardadas no PNG;
na futura malha, os valores deverão ser recuperados através da mesma amplitude
(`375..1993 m`) ou de uma escala vertical definida pelo projecto.

## Ficheiros

- `assets/source/N40W008.hgt.gz` — tile Mapzen Skadi comprimido descarregado;
- `assets/source/N40W008.hgt` — fonte descomprimida;
- `assets/processed/heightmap_covilha_257.png` — heightmap preparado;
- `scripts/prepare_heightmap.py` — procedimento reprodutível da conversão.

## Verificação de integridade

- `N40W008.hgt.gz`: `07a53003853c120b78006cf282d02f19d1161600997ed7ca713495996a4640ae`;
- `N40W008.hgt`: `b0cfe272a0bf7a6957067f210e88777076a55e1ea2dcd637fead6a59890e759b`;
- `heightmap_covilha_257.png`: `23bbbfff229b47cf523f5b7682213726b7bddf1bf9c81296795d4bed3484aaf5`.

## Como obter a alternativa DGT manualmente

1. Criar uma conta no Centro de Dados da DGT: <https://cdd.dgterritorio.gov.pt/>;
2. Procurar o produto **MDT** e escolher, preferencialmente, `MDT-2m` para
   limitar o volume de dados;
3. Seleccionar uma área em redor da Covilhã/Serra da Estrela;
4. Descarregar os GeoTIFF correspondentes aos tiles seleccionados;
5. Mosaicar e recortar os GeoTIFF no QGIS;
6. Reamostrar para `257 × 257` e exportar como PNG de 8 bits em tons de cinzento;
7. Actualizar este registo com a data, os tiles DGT, as altitudes mínima/máxima
   e o novo checksum.

Referências oficiais: <https://www.dgterritorio.gov.pt/atividades/cartografia/cartografia-topografica/modelos-digitais>
e <https://www.dgterritorio.gov.pt/levantamento-lidar-de-portugal-continental-0>.
