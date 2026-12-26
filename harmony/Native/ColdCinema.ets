import plugin from 'libentry.so';
import { flightLine } from './FlightLog';
import { prismLine, prismSource } from './PrismFilm';

@Component
export struct ColdCinema {
  @StorageLink('ppSurfaceReady') ready: boolean = false;
  @StorageLink('ppLaunchFailed') failed: boolean = false;
  @StorageLink('ppFront') @Watch('visibilityChanged') front: boolean = true;
  @State ticket: number = 0;
  @State playing: boolean = false;
  @State elapsed: number = 0;
  @State duration: number = 0;
  @State waiting: number = 0;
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
    if (!this.ready) {
      this.waiting++;
    }
    const value: number = plugin.filmRequest();
    const id: number = Math.abs(value);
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
      this.ticket = id;
    } else if (this.gameHold !== (value < 0)) {
      this.gameHold = value < 0;
      this.visibilityChanged();
    }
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
    plugin.filmNotify(this.ticket, event);
    this.player.stop();
  }

  build() {
    Stack({ alignContent: Alignment.Bottom }) {
      if (!this.ready) {
        Column({ space: 20 }) {
          Text('P A S T   P E R I H E L I O N      /      0 7')
            .fontSize(14).fontColor('#7DDADF').letterSpacing(1)
          Text('近日点之后   /   Past Perihelion').fontSize(36).fontColor('#E6EDF2').fontWeight(FontWeight.Medium)
          if (this.failed) {
            Text('资源未能载入，请检查存储空间后重试。 / Check free space and try again.').fontColor('#FFBD74').fontSize(15)
          } else {
            LoadingProgress().width(32).height(32).color('#8BDCE6')
            Text(this.waiting < 30 ? '正在读取航行记录  /  Reading flight log' : this.waiting < 110 ?
              '正在准备休眠舱和地表  /  Preparing the landing site' : '首次加载需要一点时间  /  Initial setup may take a moment')
              .fontSize(16).fontColor('#C4D6DD')
          }
        }.justifyContent(FlexAlign.Center).width('100%').height('100%').backgroundColor('#09141E')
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
        Text((Math.floor(this.ticket / 2) % 8 === 0) ? flightLine(this.elapsed, this.ticket % 2 === 1) : prismLine(Math.floor(this.ticket / 2) % 8, this.elapsed, this.ticket % 2 === 1))
          .fontSize(Math.floor(this.ticket / 2) % 8 === 0 && this.elapsed < 10.1 ? 28 : 17).fontColor('#F0F7FA').textAlign(TextAlign.Center)
          .shadow({ radius: 4, color: '#000000' }).padding({ left: 34, right: 34, bottom: 78 })
        Row({ space: 16 }) {
          Text(this.ticket % 2 === 1 ? '07   /   Flight log' : '07    /    航行记录').fontColor('#A9D6DD').fontSize(14)
          if (this.duration > 0) {
            Progress({ value: this.elapsed, total: this.duration, type: ProgressType.Linear })
              .color('#79C6CF').backgroundColor('#344454').layoutWeight(1).height(3)
          } else {
            Blank().layoutWeight(1)
          }
          Button(this.ticket % 2 === 1 ? (this.playing ? 'Pause' : 'Play') : (this.playing ? '暂停' : '继续')).fontColor('#DDE9F2').fontSize(15)
            .height(40).width(80).backgroundColor('#91253947').onClick(() => this.toggle())
          Button(this.ticket % 2 === 1 ? 'Skip' : '跳过').fontColor('#D0F6FF').fontSize(15).height(40).width(80)
            .backgroundColor('#91253947').onClick(() => this.finish(2))
        }.padding({ left: 38, right: 38, bottom: 24 }).width('100%')
      }
    }.width('100%').height('100%')
      .visibility(this.ready && this.ticket === 0 ? Visibility.None : Visibility.Visible)
      .hitTestBehavior(this.ready && this.ticket === 0 ? HitTestMode.None : HitTestMode.Default)
  }
}
