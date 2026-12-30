# FA♂GAKKI

> My name is Van.
> I'm an artist, a performance artist.
> I am hired so people can fulfill their fantasies...their
> DEEP♂DARK♂FANTASY

音MAD制作用の動画付きVST3音源（インストゥルメント）。

## ファ楽器

VAN様（ヴァン・ダークホーム）がビオに対して言い放った
「Fuck♂you」という台詞の「ファ」の部分を用いる音源。
「ファーカッション」「ファゴット」とも呼ばれる。
非常に汎用性が高く、レスリングシリーズMADでは
「ケツドラム」と並ぶ音源として使われ続けている。

本プラグインは、そのファ楽器をDAW上で直接演奏できるようにしたものである。
短い動画（音声付き）1本を埋め込み、MIDIノートオンのたびに頭から再生し直す。
再生速度は原速固定で、音程だけがノートに追従する（SoundTouchピッチシフト）。
プラグインウィンドウ内では映像が再生位置に同期して再生される。
和音を弾くと、鳴っているノート数ぶん映像がタイル状に並ぶ。
歪みねぇな。

なお、VAN様はMAD動画の存在を知った際、ブログでいくつかの動画を紹介しており、
それらには「ダーク♂公認」というタグが付けられている。
本プラグインも公認を目指す。仕方ないね。

## 特徴

- 最大8ボイスのポリフォニック・リトリガー
- 低遅延ピッチシフト（48kHzで約36ms）。短い音符でも映像が追従する
- 素材の原音程が半音からずれていても Fine (cents) で補正可能
  （デフォルト素材の「ファ」は A#3 +22セント）
- 表示モード3種
  - **Tiles**：和音をタイル表示。音程で上下・傾き、ベロシティでズーム
  - **Visualizer**：MIDIビジュアライザー風スクロール（縦／横選択式）
  - **3D Space**：宇宙空間を手前から奥へ飛んでいくFPS視点
- Auto Cam：音程の重心にカメラが自動追従（Visualizer／3D Space）
- キメ音（強い・休符明け・跳躍・拍頭）で♂マークが素材の後ろで回転発光するFX
- BEAT FX：ホストのテンポに連動した素材の拍動
- BGオフで単色背景（ブルーバック等、6色パレット）
- Cutout：Van Darkholmeの人物切り抜き表示
- 素材プルダウン＋Random（複数素材対応、現状は「Fuck You」のみ）
- Neural DSP風UI、♂マーク型ノブ、MIDI CC対応（CC20〜29）
- マスターFX：HPF / LPF / Drive（サチュレーション＋ビットクラッシュ）/
  Delay（付点八分、テンポ同期）

## 名♂言

- 「Fuck♂You」
  VAN様の記念すべき第一声にして、彼を語る上では避けることの出来ない台詞。
  哲学者達により「ファ楽器」として昇華される。
- 「BOY♂NEXT♂DOOR」
  「とても親しみやすい男♂子」という意味を持つ。
- 「DEEP♂DARK♂FANTASY」
  その真意は妖精哲学者ですら未だ分かった者はいない。

## パラメータ

ノブは3グループ。括弧内はMIDI CC。

### SOUND
- Fine (cents)（CC20）：原音程のずれ補正（-100〜+100）
- Release（CC21）：ノートオフ後のフェード時間
- Gain（CC22）：出力ゲイン

### FX
- HPF（CC23）/ LPF（CC24）：マスターフィルタ
- Drive（CC25）：サチュレーション＋ビットクラッシュ
- Delay（CC26）：付点八分ディレイのミックス

### VISUAL
- Motion（CC27）：映像の動きの大きさ（上下・傾き・ズーム・揺れ）
- FX Freq（CC28）：キメFXの発生頻度（0でオフ）
- Beat FX（CC29）：テンポ連動拍動の強さ

### その他
- 素材プルダウン / Random：素材選択
- Root Lock：何を入力しても原音程で再生
- Loop：素材の終端でループ
- Flip（Off / Alternate / Always）：映像の左右反転
- Reverse（Off / Video / Audio+Video）：逆再生
- Display（Tiles / Visualizer / 3D Space）、Scroll（Vertical / Horizontal）
- Viz Spd / Viz Y / Viz Zoom、Cam Yaw / Cam Pitch、Auto Cam
- BG（背景オンオフ＋色パレット）、Cutout（人物切り抜き）

## ビルド（Windows）
前提：Visual Studio 2022（C++ワークロード）、CMake、Git。

    powershell -ExecutionPolicy Bypass -File build-windows.ps1

VST3は %LOCALAPPDATA%\Programs\Common\VST3 に配置される（管理者権限不要）。
DAWで再スキャンすれば Instrument として表示される。

## 素材の差し替え
自分の動画素材を使う場合は、素材パックを作って再ビルドする。

    python3 tools/make_pack.py your-video.mp4 asset/asset.zip --root 58 --cents 22

--root は素材の声の原音程（MIDIノート番号、A3=57）。
--cents は半音からのずれ。--crop W:H:X:Y で切り抜きも可能。

## 構成
- JUCE 8（VST3 + Standalone）
- SoundTouch（LGPL）によるピッチシフト
- 素材は asset.zip（meta.json + audio.wav + JPEGフレーム列）をバイナリ埋め込み

## ライセンス
コードはMIT。SoundTouchはLGPL、JUCEは各ライセンスに従う。
埋め込み素材の権利は各権利者に帰属する。
追記・修正はVAN様のダーク♂潮干狩りを受けてからお願いします。
