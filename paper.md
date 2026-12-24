# SparseXML: 組み込みシステム向け軽量XMLパーサの評価

## 概要
本論文では、組み込みシステムに適した軽量XMLパーサであるSparseXMLの機能および性能を検証し、既存のXML処理ライブラリとの比較を行う。SparseXMLは1KBの固定バッファを利用することで最小限のメモリ使用量を実現し、イベント駆動型のSAXスタイルインタフェースを提供する。また、XMLは任意の位置で分割して逐次入力でき、W3CのEXI（Efficient XML Interchange）フォーマットについても、スキーマなしとスキーマ情報付きの両方に対応するデコーダを備える。本研究では、関連研究の調査を行った上で、テストスイートと、M5Paper上のニュースアプリを用いた評価を実施した。

## 1. イントロダクション
近年、IoTや組み込みデバイスの増加に伴い、リソース制約の厳しい環境でもXMLデータを扱う需要が高まっている。従来のlibxml2 [21] などのフル機能XMLパーサはメモリ使用量やコードサイズが大きく、8ビットマイコンなどの小規模デバイスでは使用が難しい。SparseXMLはこの課題に対応するため、機能を最小限に絞りつつ、コメントやエンティティ処理など必要十分な機能を持たせたパーサとして開発された [6]。

本論文では、SparseXMLの設計方針と主要機能を解説し、関連研究との比較を通して本ライブラリの有用性を明らかにする。また、提供されているテストスイートを用いて正確性と拡張機能の動作を確認し、組み込み環境における利用可能性を評価する。

## 2. 関連研究
SparseXMLは、IoT機器の通信とXMLの交点に位置する。関連研究を、SparseXMLとの関係によって3つに分けて整理する。

### 2.1 IoTの通信規格におけるXMLとEXI
IoTの通信規格には、XMLやEXIでメッセージを表現するものが多い。これらは、SparseXMLが機器上で解析する対象である。

- **SenML（RFC 8428）** [12]: センサの測定値を表すIETFの形式で、共通のデータモデルをJSON、CBOR、XML、EXIの4つで表現できる。
- **IEEE 2030.5（Smart Energy Profile 2.0）** [13]: 電力機器向けのREST型プロトコルで、メッセージをXMLまたはEXIで符号化する（`application/sep+xml`、`application/sep-exi`）。
- **XMPPのIoT拡張**: XEP-0323〜0326がセンサデータや制御を、XEP-0322がEXIによる圧縮を定める [14]。ただし、XEP-0322は現在Deferredの状態である。
- **ISO 15118、DIN 70121**: 電気自動車と充電器の通信規格で、スキーマ情報付きEXIを使う。OpenV2G [10] やcbExiGen [11] は、これらのスキーマ専用のコーデックを生成する。

いずれの規格でも、メッセージの形式はスキーマで決まっている。SparseXMLが検証をホストに任せ、機器では決まった形式のメッセージを読むことに専念する設計（6.4節）は、こうした用途を前提としている。

### 2.2 制約のある機器でのEXI処理
テキストのXMLは機器には重すぎるとして、EXIで解決しようとする研究がある。SparseXMLとは同じ問題に、EXIの側から取り組んでいる。

- **Käbischら（WEBIST 2012）** [15]: テキストのXMLは、解析の計算量とメモリ消費のためにマイコンでは使えないとしたうえで、EXIのデータをXPathの購読条件で絞り込む方式を示した。対象としたのは、24MHzのCortex-M3、RAM 8KB、フラッシュ128KBの機器である。
- **Kyusakovら（ACM Transactions on the Web, 2014）** [16]: 組み込み向けのEXI実装EXIP [9] を、組み込み機器でWebサービスを開発する枠組みとして示した。
- **Peintner（博士論文, 2014）** [17]: EXIficient [8] の作者で、組み込み機器でのEXIについて、実行時のメモリ使用を抑え、その増え方を予測する手法を論じた。
- **W3C「EXI Profile for limiting usage of dynamic memory」（2014年勧告）** [18]: センサやマイコンのような低メモリの機器向けに、EXIの動的メモリの使用を制限するプロファイルを定めた。SparseXMLがヒープを使わないことと、同じ問題意識に立つ。
- **佐藤・土井・寺本（情報処理学会論文誌 コンシューマ・デバイス&システム, 2012）** [19]: XMLを経由せずにEXIを直接扱う「XML-Less EXI」を提案し、ZigBee SEP 2.0のデータ形式に対応した家電用の通信アダプタを試作して評価した。

これらの研究は、テキストのXMLを機器で扱うことは難しいという前提に立つ。SparseXMLは、テキストのXMLも約1.2KBのRAMと約3KBのコードで解析できることをESP32で示し（5章）、さらにEXIも同じインタフェースで扱える。

### 2.3 組み込み向けのXMLパーサ
SparseXMLと直接比較される、組み込み向けの軽量なパーサには次のようなものがある。

- **TinyXML [2]、TinyXML-2 [7]**: 小規模ながらDOMツリーを構築する方式をとり、メモリ使用量が文書の大きさに比例する。
- **Mini-XML** [3]: 標準Cライブラリ以外に依存しない設計が特徴だが、DOMベースであるためデータ量に比例してメモリを消費する。
- **libexpat** [1]: ストリーミング型の実装で、メモリ効率は良いもののコードサイズが相対的に大きい。
- **saxml** [20]: ESP32などのマイコン向けのSAX型パーサで、文書を1文字ずつ受け取り、ヒープに文書を保持しない。

SparseXMLはSAXスタイルのイベント駆動型であり、DOMツリーを構築しないためメモリ使用量が非常に小さい。また、組み込みシステムで一般的に不足しがちなヒープ領域を一切使用せず、固定サイズのバッファのみで処理を完結させる点が他ライブラリと異なる。`sxml_init_explorer()`で呼び出し側が用意したメモリに解析器を配置でき、EXIの作業領域も`sxml_set_exi_workspace()`で静的バッファを渡せるため、ヒープが存在しないシステムや、動的メモリアロケーションを避ける必要がある組み込み環境でも利用可能である。

## 3. 設計
関連研究で挙げた各ライブラリはいずれも一長一短であり、組み込み用途で"そのまま"利
用するには課題が残る。TinyXMLやMini-XMLはDOMベースのため柔軟だが、データ量に比例
してヒープを消費し、コピペして使うにはソースが大きい。libexpatは高速かつ信頼性も
高いが、コードサイズが数十KB規模となり、ビルドや依存設定が煩雑である。

SparseXMLではこれらの問題点を解決するため、以下の設計方針を採った。

1. **ソースコードの単純化**: `sparsexml.h` を含むわずか3ファイルのみで構成し、外部
   依存を極力排した。必要に応じてプロジェクトへそのままコピーして利用できる。
2. **固定1KBバッファ**: 動的メモリ確保を行わず、構造体内の固定長バッファのみで解析す
   る。これにより、ヒープを持たないマイコンでも動作し、メモリ使用量が予測可能である。
3. **SAXスタイルのイベント駆動**: DOMツリーを構築せず、逐次コールバックで処理する
   ことでメモリフットプリントを最小化する。
4. **機能の選択的実装**: コメント、CDATA、エンティティ、名前空間、簡易DOCTYPEとい
   った基本機能に絞り、DTD検証や高度な名前空間URI解決などは省略した。スキーマに
   よる検証はデバイスでは行わず、開発環境（ホスト）で行う方針である（6.4節）。
5. **EXI（Efficient XML Interchange）サポート**: W3C標準のバイナリXMLフォーマット [4][5] に
   対応した。組み込みの文法（built-in grammar）と文法学習、文字列テーブルを実装し、
   EXIficientで生成したストリームをXMLと同じコールバックで受け取れる。スキーマ情報付き
   EXIはホストでスキーマから生成した文法の表を使ってデコードする。EXIは文書全体を
   メモリに置いてデコードし、途中で切れたデータはエラーとして報告する。

こうした設計により、組み込み向けプロジェクトにおいてソースコードをそのまま取り込
み、最小限の構成で利用できる点が特徴となっている。

### 機能比較表
以下にSparseXMLと既存ライブラリの主な機能差を示す。SparseXMLで省かれている機能に
ついては、組み込み環境でのメモリ制約や実装規模を考慮した結果である。

| 機能                     | libexpat | TinyXML | Mini-XML | SparseXML | 省かれている理由 |
|-------------------------|:-------:|:------:|:-------:|:--------:|-----------------|
| DOM構築                 | ×       | ○      | ○       | ×        | メモリ使用を抑えるため |
| SAXスタイル             | ○       | ×      | ×       | ○        | - |
| コメント解析           | ○       | ○      | ○      | ○        | - |
| CDATA                   | ○       | ○      | ○       | ○        | - |
| 標準エンティティ       | ○       | ○      | ○       | ○        | - |
| 数値文字参照           | ○       | △      | △      | ○        | - |
| 拡張HTMLエンティティ   | ×       | ×      | ×       | ○        | 必要最低限の文字集合のみ実装 |
| 名前空間               | ○       | △      | △      | ○        | URI解決など高度機能を省略 |
| DOCTYPE解析           | ○       | ×      | △      | ○        | 検証処理は未実装 |
| EXI（バイナリXML）      | ×       | ×      | ×       | ○        | - |
| 部分データ処理（XML）   | △       | ×      | ×      | ○        | 任意位置で分割して入力可能 |
| DTD検証               | ○       | ×      | ×      | ×        | デバイスでは行わず、ホストで検証する方針 |

## 4. 実装
SparseXMLは`examples/simple.c`に示されるように、ユーザがコールバック関数を登録する形式で利用する。主なAPIは以下のとおりである。

```c
SXMLExplorer* sxml_make_explorer(void);
void sxml_destroy_explorer(SXMLExplorer* explorer);
// コールバックは通知元のexplorerと文字列を受け取る
typedef unsigned char (*SXMLCallback)(SXMLExplorer* explorer, char* text);
void sxml_register_func(SXMLExplorer* explorer,
                       SXMLCallback tag_func,
                       SXMLCallback content_func,
                       SXMLCallback attribute_key_func,
                       SXMLCallback attribute_value_func);
void sxml_set_user_data(SXMLExplorer* explorer, void* user_data);
void* sxml_get_user_data(SXMLExplorer* explorer);
unsigned char sxml_run_explorer(SXMLExplorer* explorer, const char* xml);
unsigned char sxml_finish(SXMLExplorer* explorer);        // 文書が途中で切れていないか
unsigned char sxml_is_truncated(SXMLExplorer* explorer);  // 値が切り詰められたか

// EXIサポート用のAPI（EXI用のexplorerを作って使う）
SXMLExplorer* sxml_make_exi_explorer(void);
void sxml_set_exi_schema(SXMLExplorer* explorer, const SXMLExiSchema* schema);
void sxml_set_exi_options(SXMLExplorer* explorer, unsigned char options);
void sxml_set_exi_workspace(SXMLExplorer* explorer, void* buf, unsigned int size);
unsigned char sxml_run_explorer_exi(SXMLExplorer* explorer,
                                   const unsigned char* exi,
                                   unsigned int len);
```

エンティティ処理や名前空間処理はオプションとして有効化でき、用途に応じて機能を絞ることが可能である。詳細なAPIはリポジトリの`README.md`で解説されている [6]。
本リポジトリにはベンチマークやテスト用の多数のファイルが含まれているが、ライブラリ本体は`sparsexml.h`、`sparsexml-priv.h`、`sparsexml.c`の3ファイルのみで構成されている。利用者が確認すべき公開インタフェースは`sparsexml.h`だけである。

## 5. 評価
### 5.1 テスト環境
評価はリポジトリに含まれる自動テストスイートを用いて行った。`make test`コマンドを実行すると78件のテストが走り、コメント、CDATA、エンティティ処理、名前空間、分割入力、EXI処理などの機能を確認できる。EXIのテストでは、EXIficient [8] で生成した`.exi`のデコード結果が、元の`.xml`を解析した結果とイベント単位で一致することを確認している。実行結果はすべて成功であった。

性能は実機のM5Paperと手元のx86-64環境で測定した。

| | M5Paper | x86-64 |
|---|---|---|
| CPU | ESP32（Xtensa LX6、240MHz） | Intel Core i7-6600U（2.6GHz） |
| コンパイラ | gcc 14.2.0（ESP-IDF 5.5.1）、`-O2` | gcc 16.2.1、`-O2` |
| libexpat | 2.11.0 | 2.8.4 |
| TinyXML-2 | 11.0.0 | 11.0.0 |

### 5.2 メモリ構造と使用量
SparseXMLはXMLの解析中にヒープを確保せず、SXMLExplorer構造体の中の固定長バッファのみで処理を行う。構造体の大きさはESP32、x86-64ともに約1.2KBで、呼び出し側が用意したメモリに置くこともできる。

```
SXMLExplorer構造体 (約1.2KB):
├── パーサ状態
├── 固定バッファ (1KB)
└── コールバック関数ポインタ
```

一般的なDOM型パーサではXML文書のサイズに比例してメモリを消費するが、SparseXMLではイベント処理直後にデータを破棄できるため、使用量は文書のサイズに関係なく一定である。EXIのデコードでは、文字列テーブルと学習した文法を保持する作業領域を別途使用する。

コードサイズはESP32（`-Os`）でXMLのみが3.0KB、EXI込みで7.2KB、スキーマ情報付きEXIまで含めると9.9KBである。x86-64（`-Os`）ではXMLのみで約4.5KBとなる。

### 5.3 ニュースアプリによる比較
M5PaperにはSparseXMLを使ったニュースリーダを実装している。WiFiでRSSを受信し、受信した断片をそのまま解析して、記事の一覧を電子ペーパーに表示するアプリである。

このアプリのうち、RSSを1KBずつ受け取って記事の一覧を作る処理を、SparseXML、libexpat、TinyXML-2でそれぞれ実装し、M5Paperの上で比較した（`bench/esp32`）。入力は実際に配信されているRSS（41,466バイト、記事60件）で、測定の条件を揃えるためフラッシュに置いた。通信と画面表示は含まない。3つの実装が作る一覧は、すべて一致した。

| | SparseXML | libexpat | TinyXML-2 |
|---|---:|---:|---:|
| 解析のみの時間 | 18.1ms | 47.5ms | 12.9ms |
| 一覧を作り終えるまでの時間 | 46.1ms | 86.5ms | 44.9ms |
| 解析のみのピークヒープ | 1,244バイト | 12,244バイト | 158,224バイト |
| 一覧を含むピークヒープ | 58,360バイト | 67,268バイト | 158,508バイト |
| ファームウェアの増加 | 5.4KB | 91.9KB | 35.0KB |
| パーサごとに書いたコード | 36行 | 34行 | 39行 |

時間は5回測った最小値である。TinyXML-2のヒープには文書全体を溜める受信バッファも含まれる。ファームウェアの増加はパーサを使わない同じアプリとの差である。

解析が最も速いのはTinyXML-2であった。ただし、文書全体を受信するまで解析を始められず、SparseXMLの約127倍のヒープを使う。一覧を作り終えるまでの時間で見ると、SparseXMLとの差は1ms程度しかない。libexpatはSparseXMLと同じように断片を処理できるが、時間は約1.9倍、ファームウェアの増加は約17倍になった。

ヒープの差は実際のアプリで重要になる。WiFiとTLSを使うニュースリーダでは、SparseXMLで解析しても内部RAMの空きが最小で約100KBまで減った。TinyXML-2に置き換えるとピークがさらに約100KB増えるため、計算上は内部RAMをほぼ使い切る。M5Paperは外付けのPSRAMを備えるが、それを持たないESP32では余裕がない。

### 5.4 x86-64での処理速度
`bench/bench` で短い文書を繰り返し解析し、合計時間を測った。値は3回実行した中央値である。

| ベンチマーク | 反復回数 | SparseXML | libexpat | TinyXML-2 |
|-------------|--------:|----------:|------:|----------:|
| 基本XML（71バイト） | 100,000 | 0.037s | 0.257s | 0.112s |
| 混合コンテンツ | 50,000 | 0.437s | 1.372s | 0.636s |
| Unicode文字 | 30,000 | 0.202s | 0.613s | 0.246s |
| 3階層×5要素 | 10,000 | 0.056s | 0.168s | 0.106s |
| 5階層×8要素 | 5,000 | 0.095s | 0.253s | 0.116s |
| 7階層×10要素 | 2,000 | 0.070s | 0.209s | 0.095s |

SparseXMLはlibexpatより2.7〜7.0倍、TinyXML-2より1.2〜3.1倍速かった。5.3節のRSSではTinyXML-2の方が速く、速度の順位は文書の内容や環境によって変わる。

### 5.5 スキーマ情報付きEXIの効果
センサの測定値を表す1つのメッセージを、XML、スキーマなしのEXI、スキーマ情報付きEXI（strict）で用意し、M5Paperでデコードした。

| | XML | EXI | スキーマ情報付きEXI |
|---|---:|---:|---:|
| データ | 439バイト | 245バイト | 52バイト |
| EXIの作業領域 | なし | 2,336バイト | 288バイト |
| ピークヒープ | 1,244バイト | 3,616バイト | 1,472バイト |
| 時間 | 0.21ms | 0.61ms | 0.23ms |

スキーマ情報付きEXIでは、データがXMLの約8分の1になり、作業領域もスキーマなしの約8分の1で済んだ。要素名と文法は、ホストで生成した表としてフラッシュに置かれる。このメッセージの表は650バイトである。時間はXMLとほぼ変わらないため、利点は通信量の小ささにある。

なお、M5Paperでの時間は同じ処理でもファームウェアのビルドによって2割ほど変わることがあったため、この程度の差は優劣とみなさない。

## 6. 考察
SparseXMLの最大の利点は、メモリフットプリントの小ささと依存性の少なさである。イベント駆動型であるため、ユーザは必要な情報のみを逐次処理でき、不要なデータの保持を避けられる。

### 6.1 パーサの使い分け
速度はパーサを選ぶ決め手にならない。41KBのRSSの解析はどのパーサでも50ms以内に終わるが、115,200bpsのシリアル通信では同じRSSの受信に約3.6秒かかる。組み込み機器で差が出るのは、RAM、ヒープ、コードサイズである。

- SparseXML: メッセージの形式が決まっていて、RAM、ヒープ、コードサイズを節約したい機器に向く。
- libexpat: 整形式の検査や名前空間URIの解決など、XMLの仕様を広く扱う必要がある場合に向く。
- TinyXML-2: RAMに余裕があり、文書を自由に参照・変更したい場合に向く。

### 6.2 EXI実装との比較
EXIの実装は、汎用だが大きいものと、小さいが特定のスキーマ専用のものに分かれる。

- EXIficient [8]: 仕様全体を実装しているが、Javaで書かれておりマイコンでは動かない。SparseXMLはテストデータの生成と文法の表の生成にEXIficientを使っている。
- EXIP [9]: 組み込み向けのC実装で、スキーマ情報付きEXIにも対応する。ただし、最終更新は2014年で、アルファ版のままである。
- OpenV2G [10]、cbExiGen [11]: ISO 15118やDIN 70121のスキーマから、専用のコーデックのコードを生成する。

SparseXMLがスキーマから生成するのはコードではなく表である。デコーダは共通で、スキーマが増えても表が増えるだけで済む。アプリケーションはXMLとEXIを同じコールバックで受け取れる。

### 6.3 実装の最適化
XMLの状態機械は1文字単位で処理し、コメントやCDATAの終端判定に先読みを使わないため、入力をどの位置で分割しても同じイベント列が得られる。XMLとEXIのexplorerはどちらも共通部分（コールバック、オプション、通知用バッファ）を先頭に持つ構造体で、同じ関数で扱える。解析状態はすべてexplorer内にあり、コールバックは引数で受け取ったexplorerから`sxml_get_user_data()`で利用者データにたどり着けるため、グローバル変数を必要としない。使わない機能はビルド時に外せる。`SXML_NO_EXI`を定義すればXML専用になり、スキーマ情報付きEXIは`SXML_EXI_SCHEMA`を定義したときだけ組み込まれる。

### 6.4 制限事項と今後の展望
複雑なXML仕様には対応していないため、利用範囲は限定される。主な制限は以下のとおりである。

- 検証: DTD検証、スキーマ検証、タグの対応の検査は行わない。通信相手のメッセージ形式はファームウェアのビルド時点で決まっているため、検証は開発環境（ホスト）で行う方針である（`FUTURE.md`）。
- 長い値: 1,023バイトを超える値は切り詰める。切り詰めは`sxml_is_truncated()`で確認でき、上限は`SXMLElementLength`でビルド時に変えられる。
- EXI: ストリーム全体をメモリに置く必要がある。圧縮、ヘッダ内のオプション、`xsi:type`、スキーマのワイルドカードには対応せず、エンコーダもない。
- スキーマの変更: 送信側と受信側でスキーマのバージョンが違っても検出できず、誤った値になることがある。

実機での評価はESP32の1機種のみであり、他のマイコンでの測定は今後の課題である。オプションとしてバッファサイズの可変化や、ストリーミング性能の向上を図ることで、より幅広い応用が期待できる。

## 7. 結論
本論文では、組み込み向け軽量XMLパーサSparseXMLを取り上げ、その機能、関連研究との比較、テストと実機による評価結果を報告した。SparseXMLは1KBバッファのみでXMLを解析でき、コメントやエンティティ処理など実用的な機能を備えている。W3C標準のEXIもスキーマの有無にかかわらず同じインタフェースで扱える。

M5Paperのニュースアプリによる比較では、41KBのRSSを約1.2KBのRAMと5.4KBのコードで解析できた。速度で常に勝るわけではないが、RAMとコードサイズは比較した3つの中で最も小さく、メッセージの形式が決まった組み込み機器では有力な選択肢となる。

## 8. 参考文献
1. Clark, J., & Expat project. "Expat XML Parser." 1998. https://libexpat.github.io/
2. Thomason, L. "TinyXML." 2000. http://www.grinninglizard.com/tinyxml/
3. Sweet, M. R. "Mini-XML." 2003. https://www.msweet.org/mxml/
4. Schneider, J., Kamiya, T., Peintner, D., & Kyusakov, R. (Eds.). "Efficient XML Interchange (EXI) Format 1.0 (Second Edition)." W3C Recommendation, 11 February 2014. https://www.w3.org/TR/exi/
5. Peintner, D., & Pericas-Geertsen, S. (Eds.). "Efficient XML Interchange (EXI) Primer." W3C Working Draft, 24 April 2014. https://www.w3.org/TR/exi-primer/
6. Ikegami, H. "SparseXML: Minimal XML and EXI parser for microcontrollers." Git repository, 2013–. https://github.com/ikegam/sparsexml
7. Thomason, L. "TinyXML-2." https://github.com/leethomason/tinyxml2
8. Peintner, D. "EXIficient." https://github.com/EXIficient
9. Kyusakov, R. "EXIP: Embeddable EXI Processor in C." https://exip.sourceforge.net/
10. Siemens AG. "OpenV2G." ISO/IEC 15118 and DIN 70121 implementation in C. https://sourceforge.net/projects/openv2g/
11. chargebyte GmbH / EVerest. "cbExiGen." https://github.com/EVerest/cbexigen
12. Jennings, C., Shelby, Z., Arkko, J., Keränen, A., & Bormann, C. "Sensor Measurement Lists (SenML)." RFC 8428, IETF, 2018. https://doi.org/10.17487/RFC8428
13. IEEE. "IEEE Standard for Smart Energy Profile Application Protocol." IEEE Std 2030.5-2018 (superseded by IEEE Std 2030.5-2023). https://standards.ieee.org/ieee/2030.5/11216/
14. XMPP Standards Foundation. "XEP-0322: Efficient XML Interchange (EXI) Format." Version 0.6.0, 2018. https://xmpp.org/extensions/xep-0322.html
15. Käbisch, S., Kuntschke, R., Heuer, J., & Kosch, H. "Efficient Filtering of Binary XML in Resource Restricted Embedded Networks." Proc. WEBIST 2012, pp. 174–182, 2012. https://doi.org/10.5220/0003939001740182
16. Kyusakov, R., Puñal Pereira, P., Eliasson, J., & Delsing, J. "EXIP: A Framework for Embedded Web Development." ACM Transactions on the Web, 8(4), 2014. https://exip.sourceforge.net/publications.html
17. Peintner, D. "Efficient Exchange and Processing of Semi-structured Data in the Embedded Domain." Doctoral thesis, University of Passau, 2014. https://opus4.kobv.de/opus4-uni-passau/files/241/Peintner_Daniel.pdf
18. Fablet, Y., & Peintner, D. (Eds.). "Efficient XML Interchange (EXI) Profile for limiting usage of dynamic memory." W3C Recommendation, 9 September 2014. https://www.w3.org/TR/exi-profile/
19. 佐藤由美子, 土井裕介, 寺本圭一. "XML-Less EXIを搭載した家電用通信アダプタの試作および評価." 情報処理学会論文誌 コンシューマ・デバイス&システム, Vol.2, No.2, pp.54–62, 2012. https://ipsj.ixsq.nii.ac.jp/record/87776/files/IPSJ-TCDS0202007.pdf
20. zorxx. "saxml." ESP-IDF component, https://components.espressif.com/components/zorxx/saxml
21. Veillard, D., et al. "libxml2." https://gitlab.gnome.org/GNOME/libxml2
