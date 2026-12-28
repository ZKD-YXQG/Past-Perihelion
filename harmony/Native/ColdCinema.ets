import plugin from 'libentry.so';
import { flightLine } from './FlightLog';
import { prismLine, prismSource } from './PrismFilm';

// Keep the first frame vector-based, including while the UE textures mount.
@Builder
function prismDial() {
  Stack({ alignContent: Alignment.Center }) {
    Ellipse({ width: 118, height: 34 }).fill(Color.Transparent).stroke('#807BC0AF').strokeWidth(1).rotate({ angle: 26 })
    Ellipse({ width: 118, height: 34 }).fill(Color.Transparent).stroke('#807BC0AF').strokeWidth(1).rotate({ angle: -26 })
    Circle({ width: 82, height: 82 }).fill(Color.Transparent).stroke('#BBD8B784').strokeWidth(1)
    Circle({ width: 74, height: 74 }).fill(Color.Transparent).stroke('#507BC0AF').strokeWidth(1)
    LoadingProgress().width(48).height(48).color('#EAC58D')
  }.width(124).height(86)
}

@Component
export struct ColdCinema {
  @StorageLink('ppSurfaceReady') ready: boolean = false;
  @StorageLink('ppLaunchFailed') failed: boolean = false;
  @StorageLink('ppFront') @Watch('visibilityChanged') front: boolean = true;
  // A prepared XComponent can still contain no submitted game frame.
  @State cover: number = -1;
  @State ticket: number = 0;
  @State playing: boolean = false;
  @State private captions: boolean = false;
  @State elapsed: number = 0;
  @State duration: number = 0;
  @State waiting: number = 0;
  @State private viewport: number = 900;
  private textSize(): number {
    return Math.min(25, Math.max(16, this.viewport / 52));
  }
  private horizontalGutter(): number {
    return this.viewport < 650 ? 12 : 34;
  }
  private player: VideoController = new VideoController();
  private timer: number = -1;
  private userHold: boolean = false;
  private gameHold: boolean = false;
  private reported: boolean = false;

  aboutToAppear(): void {
    this.timer = setInterval(() => this.poll(), 150);
    this.poll();
  }
  aboutToDisappear(): void {
    if (this.timer >= 0) {
      clearInterval(this.timer);
      this.timer = -1;
    }
    if (this.ticket > 0) {
      this.finish(3);
    }
  }
  private visibilityChanged(): void {
    if (this.ticket > 0 && !this.reported) {
      if (!this.front || this.gameHold || this.userHold) {
        this.player.pause();
      } else {
        this.player.start();
      }
    }
  }
  private poll(): void {
    if (!this.ready || this.cover === -1) {
      this.waiting++;
    }
    const value: number = plugin.filmRequest();
    const transition: boolean = value >= -3 && value <= -1;
    const next: number = transition ? value : 0;
    if (this.cover !== next && !(this.reported && Math.abs(value) === this.ticket && this.ticket > 0)) {
      this.cover = next;
    }
    const id: number = transition ? 0 : Math.abs(value);
    if (id !== this.ticket) {
      if (this.ticket > 0 && !this.reported) {
        this.player.stop();
      }
      this.playing = false;
      this.elapsed = 0;
      this.duration = 0;
      this.userHold = false;
      this.reported = false;
      this.gameHold = value < 0;
      // Only read bit 14 for a new movie. Toggling captions must not
      // reset the decoder, paused state, or bookmark.
      this.captions = Math.floor(id / 16384) % 2 === 1;
      this.ticket = id;
    } else if (this.gameHold !== (value < 0)) {
      this.gameHold = value < 0;
      this.visibilityChanged();
    }
  }
  private captionLine(): string {
    if (!this.captions || this.ticket <= 0 || this.reported) {
      return '';
    }
    const clip: number = Math.floor(this.ticket / 2) % 8;
    const english: boolean = this.ticket % 2 === 1;
    return clip === 0 ? flightLine(this.elapsed, english) : prismLine(clip, this.elapsed, english);
  }
  private toggleCaptions(): void {
    if (this.ticket <= 0 || this.reported) {
      return;
    }
    this.captions = !this.captions;
    plugin.filmNotify(this.ticket, this.captions ? 5 : 4);
  }
  private toggle(): void {
    this.userHold = this.playing;
    this.visibilityChanged();
  }
  private finish(event: number): void {
    if (this.reported || this.ticket <= 0) {
      return;
    }
    this.reported = true;
    this.cover = this.ticket % 2 === 1 ? -3 : -2;
    plugin.filmNotify(this.ticket, event);
    this.player.stop();
  }

  build() {
    Stack({ alignContent: Alignment.Bottom }) {
      if (!this.ready || this.failed || this.cover === -1) {
        Column({ space: 13 }) {
          Text('P A S T   P E R I H E L I O N      /      0 8')
            .fontSize(14).fontColor('#B7DFD1').letterSpacing(1)
          Text('近日点之后   /   Past Perihelion').width('91%').maxLines(2).textAlign(TextAlign.Center).minFontSize(19).maxFontSize(36).fontColor('#FFF1D2').fontWeight(FontWeight.Medium)
          if (this.failed) {
            Text('资源未能载入，请检查存储空间后重试。 / Check free space and try again.').fontColor('#FFBD74').fontSize(15)
          } else {
            prismDial()
            Text(this.waiting < 30 ? '正在读取航行记录  /  Reading flight log' : this.waiting < 110 ?
              '正在准备休眠舱和地表  /  Preparing the landing site' : '首次加载需要一点时间  /  Initial setup may take a moment')
              .fontSize(16).fontColor('#D7E5DE').width('91%').textAlign(TextAlign.Center).maxLines(2).minFontSize(13).maxFontSize(16)
          }
        }.justifyContent(FlexAlign.Center).width('100%').height('100%')
          .linearGradient({ angle: 134, colors: [['#183333', 0], ['#09171C', 0.56], ['#121C21', 1]] })
      } else if (this.cover < -1) {
        Column({ space: 13 }) {
          Text('A S T E R I A     /     0 7')
            .fontSize(13).fontColor('#A8D9C8').letterSpacing(2)
          prismDial()
          Text(this.cover === -3 ? 'Restoring control' : '正在交还控制权')
            .fontSize(17).letterSpacing(1).fontColor('#FFF1D2')
        }.justifyContent(FlexAlign.Center).width('100%').height('100%')
          .linearGradient({ angle: 134, colors: [['#183333', 0], ['#09171C', 0.56], ['#121C21', 1]] })
      } else if (this.ticket > 0) {
        Video({ src: prismSource(Math.floor(this.ticket / 2) % 8), controller: this.player })
          .objectFit(ImageFit.Contain).width('100%').height('100%')
          .backgroundColor(Color.Black).controls(false).autoPlay(true).loop(false)
          .onPrepared((value) => {
            this.duration = value.duration;
            const at: number = Math.floor(this.ticket / 16) % 1024 / 10;
            if (at > 0 && at < this.duration) {
              this.player.setCurrentTime(at, SeekMode.Accurate);
            }
          })
          .onStart(() => {
            if (this.ticket > 0 && !this.reported) {
              this.playing = true;
              plugin.filmNotify(this.ticket, 1);
              if (!this.front || this.gameHold || this.userHold) {
                this.player.pause();
              }
            }
          })
          .onUpdate((value) => {
            this.elapsed = value.time;
            if (this.ticket > 0 && !this.reported) {
              plugin.filmNotify(this.ticket, 10000 + Math.round(this.elapsed * 1000));
            }
          })
          .onFinish(() => this.finish(2))
          .onPause(() => { this.playing = false; })
          .onError(() => this.finish(3))
        Text(this.captionLine())
          .width('100%').maxLines(3).minFontSize(14)
          .maxFontSize(Math.floor(this.ticket / 2) % 8 === 0 && this.elapsed < 10.1 ? 28 : this.textSize())
          .fontColor('#F0F7FA').textAlign(TextAlign.Center)
          .shadow({ radius: 4, color: '#000000' }).padding({ left: this.horizontalGutter(), right: this.horizontalGutter(), bottom: 78 })
        Row({ space: this.viewport < 650 ? 8 : 16 }) {
          if (this.viewport >= 650) {
            Text(this.ticket % 2 === 1 ? '08   /   Flight log' : '08    /    航行记录')
              .fontColor('#A9D6DD').maxLines(1).minFontSize(12).maxFontSize(15).width(148)
          }
          if (this.duration > 0) {
            Progress({ value: this.elapsed, total: this.duration, type: ProgressType.Linear })
              .color('#79C6CF').backgroundColor('#344454').layoutWeight(1).height(3)
          } else {
            Blank().layoutWeight(1)
          }
          Button(this.ticket % 2 === 1 ? (this.captions ? 'CC On' : 'CC Off') : (this.captions ? '字幕开' : '字幕关'))
            .height(40).width(84).fontSize(14).fontColor(this.captions ? '#07121C' : '#D0F6FF')
            .backgroundColor(this.captions ? '#8BDCE6' : '#91253947')
            .onClick(() => this.toggleCaptions())
          Button(this.ticket % 2 === 1 ? (this.playing ? 'Pause' : 'Play') : (this.playing ? '暂停' : '继续')).fontColor('#DDE9F2').fontSize(15)
            .height(40).width(80).backgroundColor('#91253947').onClick(() => this.toggle())
          Button(this.ticket % 2 === 1 ? 'Skip' : '跳过').fontColor('#D0F6FF').fontSize(15).height(40).width(80)
            .backgroundColor('#91253947').onClick(() => this.finish(2))
        }.padding({ left: this.horizontalGutter(), right: this.horizontalGutter(), bottom: 24 }).width('100%')
      }
    }.width('100%').height('100%')
      .onAreaChange((previous: Area, current: Area) => {
        const width: number = Number(current.width);
        if (width > 0 && Math.abs(width - this.viewport) >= 1) {
          this.viewport = width;
        }
      })
      .visibility(this.ready && !this.failed && this.cover === 0 && this.ticket === 0 ? Visibility.None : Visibility.Visible)
      .hitTestBehavior(this.ready && !this.failed && this.cover === 0 && this.ticket === 0 ? HitTestMode.None : HitTestMode.Default)
  }
}
