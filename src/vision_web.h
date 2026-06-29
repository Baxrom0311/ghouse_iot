// vision_web.h — HTTP diagnostics for ESP32-CAM vision inference
// Browse: http://192.168.4.1/vision (auto-refresh 5s)
// CSV:    http://192.168.4.1/vision/csv
#pragma once

#if ENABLE_VISION

#include <WebServer.h>
#include <esp_heap_caps.h>
#include "states.h"
#include "vision_inference.h"

static WebServer vision_server(80);
static String vision_log;
static int vision_count = 0;

inline void vision_web_add_log(const VisionState& vs) {
    String line = String(vision_count++) + ","
        + String(millis() / 1000) + ","
        + PLANT_CLASSES[vs.class_id] + ","
        + String(vs.confidence, 3) + ","
        + String(vs.latency_ms, 1) + ","
        + String(vs.risk_score, 3) + ","
        + String(vs.health) + "\n";
    vision_log += line;
    // Cap at 100 entries
    if (vision_count > 100) {
        int nl = vision_log.indexOf('\n');
        if (nl > 0) vision_log = vision_log.substring(nl + 1);
    }
}

inline void vision_web_setup() {
    vision_server.on("/", []() {
        vision_server.sendHeader("Location", "/vision");
        vision_server.send(302);
    });

    vision_server.on("/vision", []() {
        String h = F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
            "<meta http-equiv='refresh' content='5'>"
            "<title>ESP32-CAM Vision</title>"
            "<style>body{font-family:monospace;margin:20px}table{border-collapse:collapse}"
            "td,th{border:1px solid #ccc;padding:4px 8px}th{background:#333;color:#fff}"
            ".ok{color:green}.warn{color:orange}.err{color:red}</style></head><body>");
        h += "<h2>&#x1F331; ESP32-CAM Vision Diagnostics</h2>";
        h += "<p><b>AP:</b> 192.168.4.1 | <b>Uptime:</b> " + String(millis()/1000) + "s";
        h += " | <b>Free heap:</b> " + String(ESP.getFreeHeap()/1024) + "KB";
        h += " | <b>PSRAM free:</b> " + String(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)/1024) + "KB";
        h += " | <b>Inferences:</b> " + String(vision_count) + "</p>";
        h += "<table><tr><th>#</th><th>Time(s)</th><th>Class</th><th>Conf</th>"
             "<th>Latency(ms)</th><th>Risk</th><th>Health</th></tr>";

        int start = 0;
        while (start < (int)vision_log.length()) {
            int end = vision_log.indexOf('\n', start);
            if (end < 0) break;
            String line = vision_log.substring(start, end);
            h += "<tr>";
            int pos = 0;
            for (int col = 0; col < 7; col++) {
                int next = line.indexOf(',', pos);
                if (next < 0) next = line.length();
                String val = line.substring(pos, next);
                if (col == 2) { // class
                    String cls = val == "healthy" ? "ok" : "err";
                    h += "<td class='" + cls + "'>" + val + "</td>";
                } else {
                    h += "<td>" + val + "</td>";
                }
                pos = next + 1;
            }
            h += "</tr>";
            start = end + 1;
        }
        h += "</table>";
        h += "<p><a href='/vision/csv'>Download CSV</a></p>";
        h += "</body></html>";
        vision_server.send(200, "text/html", h);
    });

    vision_server.on("/vision/csv", []() {
        String csv = "id,time_s,class,confidence,latency_ms,risk_score,health\n" + vision_log;
        vision_server.send(200, "text/csv", csv);
    });

    vision_server.on("/health", []() {
        String json = "{\"uptime\":" + String(millis()/1000)
            + ",\"inferences\":" + String(vision_count)
            + ",\"heap_free\":" + String(ESP.getFreeHeap())
            + ",\"psram_free\":" + String(heap_caps_get_free_size(MALLOC_CAP_SPIRAM))
            + "}";
        vision_server.send(200, "application/json", json);
    });

    vision_server.begin();
    log_i("Web: http://192.168.4.1/vision");
}

inline void vision_web_loop() {
    vision_server.handleClient();
}

#endif
