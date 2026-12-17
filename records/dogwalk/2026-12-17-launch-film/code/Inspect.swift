import Foundation
import AVFoundation
import CoreVideo
@main struct Inspect {
 static func main() async throws {
   setbuf(stdout,nil)
   let url=URL(fileURLWithPath:CommandLine.arguments[1])
   let asset=AVURLAsset(url:url)
   let ready=try await asset.load(.isPlayable)
   precondition(ready)
   print("AVFoundation playable",ready)
   for kind: AVMediaType in [.video,.audio] {
      let t=try await asset.loadTracks(withMediaType:kind)[0]
      let reader=try AVAssetReader(asset:asset)
      let conf:[String:Any]=kind == .video ? [kCVPixelBufferPixelFormatTypeKey as String:kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange] : [AVFormatIDKey:kAudioFormatLinearPCM,AVLinearPCMBitDepthKey:16, AVLinearPCMIsFloatKey:false]
      let out=AVAssetReaderTrackOutput(track:t,outputSettings:conf)
      out.alwaysCopiesSampleData=false
      reader.add(out)
      precondition(reader.startReading())
      let span=try await t.load(.timeRange)
      precondition(span.start.seconds==0 && span.duration.seconds==60)
      let step=try await t.load(.minFrameDuration)
      if kind == .video {print("Minimum video frame duration",step.seconds)}
      var count=0, end=0.0, maxGap=0.0, noDuration=0
      while let frame=out.copyNextSampleBuffer(){
        let p=CMSampleBufferGetPresentationTimeStamp(frame).seconds
        let duration=CMSampleBufferGetDuration(frame)
        maxGap=max(maxGap,abs(p-end))
        if duration.isNumeric {end=p+duration.seconds}
        else {
          precondition(kind == .video && step.isNumeric)
          noDuration+=1;end=p+step.seconds
        }
        if kind == .video {
          guard let pic=CMSampleBufferGetImageBuffer(frame) else { fatalError("No frame") }
          precondition(CVPixelBufferGetWidth(pic)==1080 && CVPixelBufferGetHeight(pic)==1920)
          precondition(abs(p-Double(count)/30)<0.00001)
        }
        count += CMSampleBufferGetNumSamples(frame)
      }
      print(kind.rawValue,"frames using track timing",noDuration)
      print(kind.rawValue,count,"decoded, seconds",end,"max timestamp gap",maxGap)
      precondition(reader.status == .completed && abs(end-60)<0.001 && maxGap<0.001)
      precondition(count==(kind == .video ? 1800 : 2880000))
   }
   print("PASS audio and video timeline")
 }
}
