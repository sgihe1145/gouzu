package com.gouzu.chenxi.story;

import com.neovisionaries.ws.client.*;
import java.nio.charset.StandardCharsets;

final class RaidSocket {
    private static native byte[] outgoing(int id);
    private static native void incoming(int id, byte[] bytes);

    static void start(String url, int id) {
        new Thread(() -> run(url, id), "RaidSocket").start();
    }
    private static void run(String url, int id) {
        WebSocket socket = null;
        try {
            if (!url.startsWith("wss://")) return;
            socket = new WebSocketFactory().setVerifyHostname(true).setConnectionTimeout(4500)
                .createSocket(url + "/v39/party")
                .setMaxPayloadSize(1200).setFrameQueueSize(32)
                .addListener(new WebSocketAdapter() {
                    @Override public void onBinaryMessage(WebSocket ws, byte[] msg) {
                        incoming(id, msg);
                    }
                    @Override public void onTextMessage(WebSocket ws, String msg) {
                        incoming(id, msg.getBytes(StandardCharsets.US_ASCII));
                    }
                }).connect();
            while (socket.isOpen()) {
                byte[] data = outgoing(id);
                if (data == null) break;
                if (data.length == 0) { Thread.sleep(4); continue; }
                if (data[0] == 'I' || data[0] == 'S') socket.sendBinary(data);
                else socket.sendText(new String(data, StandardCharsets.US_ASCII));
            }
        } catch (Exception ignored) {
            // The game owns retries and the room grace period.
        } finally {
            incoming(id, null);
            if (socket != null) socket.disconnect();
        }
    }
}
