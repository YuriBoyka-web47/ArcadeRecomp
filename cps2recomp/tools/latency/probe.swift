// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of cps2recomp.
//
// The window probe (docs/LATENCY.md; tools/latency/probe.sh runs it): presses a key (a CGEvent at the HID level, as
// a keyboard's) only while the game's window is in front, and times from the press to the first frame of the window,
// as the compositor showed it (ScreenCaptureKit's displayTime), in which a box of the picture has changed.
//
//   probe PID PRESSES BOX OUT.csv [SHOT.png] [KEY]
// BOX: x0,y0,x1,y1 as fractions of the game's picture, which is taken to fill the window below its title bar at 4:3
// (the port's own window: a picture wider than 4:3 is centred). SHOT: the first frame captured, the box marked.
// KEY: the macOS key code pressed (0, A: light punch on the port's keyboard). Needs Screen Recording and Accessibility
// for the app it runs from (the terminal).
import AppKit
import CoreMedia
import Foundation
import ScreenCaptureKit

_ = NSApplication.shared
let args = CommandLine.arguments
let pid = pid_t(args[1])!
let presses = Int(args[2])!
let boxF = args[3].split(separator: ",").map { Double($0)! }
let outPath = args[4]
let shotPath = args.count > 5 && !args[5].isEmpty ? args[5] : nil
let keyCode = CGKeyCode(args.count > 6 ? UInt16(args[6])! : 0)

var tb = mach_timebase_info_data_t()
mach_timebase_info(&tb)
func ms(_ t: UInt64) -> Double { Double(t) * Double(tb.numer) / Double(tb.denom) / 1e6 }

final class Probe: NSObject, SCStreamOutput {
    let lock = NSLock()
    var reference: [UInt8]? // the box before the press
    var pressAt: UInt64 = 0
    var waiting = false
    var result: (UInt64, Int)? = nil
    var frames = 0
    var shotWanted = shotPath != nil
    var width = 0, height = 0
    var boxPixels = (0, 0, 0, 0)

    func box(_ buffer: CVPixelBuffer) -> [UInt8] {
        CVPixelBufferLockBaseAddress(buffer, .readOnly)
        defer { CVPixelBufferUnlockBaseAddress(buffer, .readOnly) }
        let w = CVPixelBufferGetWidth(buffer), h = CVPixelBufferGetHeight(buffer)
        let row = CVPixelBufferGetBytesPerRow(buffer)
        let base = CVPixelBufferGetBaseAddress(buffer)!.assumingMemoryBound(to: UInt8.self)
        width = w; height = h
        // (the picture: the window's width at 4:3, at its bottom, below the title bar; or its height, centred)
        let pictureH = min(Double(h), Double(w) * 3 / 4), pictureW = pictureH * 4 / 3
        let left = (Double(w) - pictureW) / 2, top = Double(h) - pictureH
        let x0 = Int(left + boxF[0] * pictureW), y0 = Int(top + boxF[1] * pictureH)
        let x1 = max(x0 + 1, Int(left + boxF[2] * pictureW)), y1 = max(y0 + 1, Int(top + boxF[3] * pictureH))
        boxPixels = (x0, y0, x1, y1)
        var out: [UInt8] = []
        out.reserveCapacity((x1 - x0) * (y1 - y0) * 3)
        for y in y0..<y1 {
            for x in x0..<x1 {
                let p = base + y * row + x * 4
                out.append(p[0]); out.append(p[1]); out.append(p[2])
            }
        }
        return out
    }

    func changed(_ a: [UInt8], _ b: [UInt8]) -> Double {
        var n = 0
        var i = 0
        while i + 2 < a.count {
            if abs(Int(a[i]) - Int(b[i])) + abs(Int(a[i + 1]) - Int(b[i + 1])) + abs(Int(a[i + 2]) - Int(b[i + 2])) > 60 { n += 1 }
            i += 3
        }
        return Double(n) / Double(a.count / 3)
    }

    func stream(_ stream: SCStream, didOutputSampleBuffer sample: CMSampleBuffer, of type: SCStreamOutputType) {
        guard type == .screen, let buffer = sample.imageBuffer else { return }
        guard let info = (CMSampleBufferGetSampleAttachmentsArray(sample, createIfNecessary: false) as? [[SCStreamFrameInfo: Any]])?.first,
              let status = (info[.status] as? Int).flatMap(SCFrameStatus.init(rawValue:)), status == .complete else { return }
        let shown = (info[.displayTime] as? UInt64) ?? mach_absolute_time()
        let pixels = box(buffer)
        if shotWanted, let path = shotPath {
            shotWanted = false
            // (the box drawn on it in magenta, to see that it is where the press shows)
            CVPixelBufferLockBaseAddress(buffer, [])
            let row = CVPixelBufferGetBytesPerRow(buffer)
            let base = CVPixelBufferGetBaseAddress(buffer)!.assumingMemoryBound(to: UInt8.self)
            let (x0, y0, x1, y1) = boxPixels
            for y in max(0, y0 - 2)..<min(height, y1 + 2) {
                for x in max(0, x0 - 2)..<min(width, x1 + 2) where x < x0 || x >= x1 || y < y0 || y >= y1 {
                    let p = base + y * row + x * 4
                    p[0] = 255; p[1] = 0; p[2] = 255
                }
            }
            CVPixelBufferUnlockBaseAddress(buffer, [])
            let ci = CIImage(cvPixelBuffer: buffer)
            let rep = NSBitmapImageRep(ciImage: ci)
            try? rep.representation(using: .png, properties: [:])?.write(to: URL(fileURLWithPath: path))
        }
        lock.lock(); defer { lock.unlock() }
        frames += 1
        if waiting, let ref = reference, shown > pressAt {
            if changed(pixels, ref) > 0.04 {
                result = (shown, frames)
                waiting = false
            }
        } else if !waiting {
            reference = pixels
        }
    }
}

let probe = Probe()
let sem = DispatchSemaphore(value: 0)
var stream: SCStream?
Task {
    do {
        let content = try await SCShareableContent.excludingDesktopWindows(false, onScreenWindowsOnly: true)
        guard let window = content.windows.filter({ $0.owningApplication?.processID == pid && $0.frame.width > 200 })
            .max(by: { $0.frame.width < $1.frame.width }) else {
            print("no window for pid \(pid)"); exit(2)
        }
        let filter = SCContentFilter(desktopIndependentWindow: window)
        let config = SCStreamConfiguration()
        let scale = NSScreen.main?.backingScaleFactor ?? 2
        config.width = Int(window.frame.width * scale)
        config.height = Int(window.frame.height * scale)
        config.minimumFrameInterval = CMTime(value: 1, timescale: 240)
        config.pixelFormat = kCVPixelFormatType_32BGRA
        config.queueDepth = 8
        config.showsCursor = false
        let s = SCStream(filter: filter, configuration: config, delegate: nil)
        try s.addStreamOutput(probe, type: .screen, sampleHandlerQueue: DispatchQueue(label: "cap", qos: .userInteractive))
        try await s.startCapture()
        stream = s
        print("capturing window \(window.windowID) \(window.frame)")
        sem.signal()
    } catch {
        print("capture failed: \(error)"); exit(3)
    }
}
sem.wait()

let app = NSRunningApplication(processIdentifier: pid)
func front() -> Bool { NSWorkspace.shared.frontmostApplication?.processIdentifier == pid }
func key(_ down: Bool) {
    let src = CGEventSource(stateID: .hidSystemState)
    let e = CGEvent(keyboardEventSource: src, virtualKey: keyCode, keyDown: down)
    e?.post(tap: .cghidEventTap)
}

Thread.sleep(forTimeInterval: 1.0)
var lines = ["press,latency_ms"]
var done = 0, skipped = 0
while done < presses {
    if !front() {
        app?.activate()
        Thread.sleep(forTimeInterval: 0.5)
        if !front() { skipped += 1; if skipped > 20 { print("game window not in front: stopping"); break }; continue }
    }
    Thread.sleep(forTimeInterval: 0.55 + Double.random(in: 0..<0.25)) // (the jab's recovery, and a random phase)
    guard front() else { continue }
    probe.lock.lock()
    probe.waiting = true
    probe.result = nil
    probe.pressAt = mach_absolute_time()
    let at = probe.pressAt
    probe.lock.unlock()
    key(true)
    Thread.sleep(forTimeInterval: 0.05)
    key(false)
    var got: (UInt64, Int)? = nil
    for _ in 0..<100 {
        Thread.sleep(forTimeInterval: 0.005)
        probe.lock.lock(); got = probe.result; probe.lock.unlock()
        if got != nil { break }
    }
    probe.lock.lock(); probe.waiting = false; probe.lock.unlock()
    if let (shown, _) = got {
        let l = ms(shown - at)
        lines.append("\(done),\(String(format: "%.2f", l))")
        done += 1
    } else {
        print("press \(done): no change seen")
        skipped += 1
        if skipped > 20 { break }
    }
}
try? lines.joined(separator: "\n").write(toFile: outPath, atomically: true, encoding: .utf8)
let values = lines.dropFirst().compactMap { Double($0.split(separator: ",")[1]) }.sorted()
if !values.isEmpty {
    let mean = values.reduce(0, +) / Double(values.count)
    print(String(format: "%d presses: mean %.1f ms, median %.1f, min %.1f, max %.1f (frames captured %d)", values.count, mean,
                 values[values.count / 2], values.first!, values.last!, probe.frames))
}
stream?.stopCapture { _ in exit(0) }
Thread.sleep(forTimeInterval: 1)
