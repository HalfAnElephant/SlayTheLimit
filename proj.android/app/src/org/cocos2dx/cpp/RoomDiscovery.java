package org.cocos2dx.cpp;

import android.content.Context;
import android.net.nsd.NsdManager;
import android.net.nsd.NsdServiceInfo;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;

import org.cocos2dx.lib.Cocos2dxActivity;

import java.net.Inet4Address;
import java.net.InetAddress;
import java.util.ArrayDeque;
import java.util.HashMap;

// Android 允许同一对象实现发现与注册两个监听接口，让系统在不同操作完成时回调对应方法。final 限制继续派生，接口分派仍然有效。
// 平台对象负责把服务变更传回共享层，异步结果需要与发起操作时的发现轮次对应。
public final class RoomDiscovery implements NsdManager.DiscoveryListener, NsdManager.RegistrationListener {
    private static final String TYPE = "_slaylimit._tcp";
    private static final Handler MAIN = new Handler(Looper.getMainLooper());
    private static RoomDiscovery active;
    private final int generation;
    private final NsdManager manager;
    private final HashMap<String, NsdServiceInfo> known = new HashMap<>();
    private final ArrayDeque<NsdServiceInfo> pending = new ArrayDeque<>();
    private boolean publishing;
    private boolean resolving;

    private static native void changed(int generation, String name, String address, int port);
    private static native void failed(int generation);

    private RoomDiscovery(int generation) {
        this.generation = generation;
        manager = (NsdManager) Cocos2dxActivity.getContext().getSystemService(Context.NSD_SERVICE);
    }

    public static void change(int generation, String name, int port) {
        MAIN.post(() -> {
            if (active != null) active.stop();
            active = null;
            if (port < 0) return;
            active = new RoomDiscovery(generation);
            if (active.manager == null) {
                failed(generation);
                active = null;
                return;
            }
            try {
                active.publishing = port > 0;
                if (port > 0) {
                    NsdServiceInfo info = new NsdServiceInfo();
                    info.setServiceType(TYPE);
                    info.setServiceName(name);
                    info.setPort(port);
                    active.manager.registerService(info, NsdManager.PROTOCOL_DNS_SD, active);
                } else {
                    active.manager.discoverServices(TYPE, NsdManager.PROTOCOL_DNS_SD, active);
                }
            } catch (IllegalArgumentException | IllegalStateException | SecurityException error) {
                failed(generation);
                active = null;
            }
        });
    }

    private void stop() {
        try {
            if (publishing) manager.unregisterService(this);
            else manager.stopServiceDiscovery(this);
        } catch (IllegalArgumentException | IllegalStateException | SecurityException ignored) {
            // 系统已撤销注册或发现权限。
        }
        known.clear();
        pending.clear();
    }

    @Override public void onServiceFound(NsdServiceInfo info) {
        MAIN.post(() -> {
            String name = info.getServiceName();
            if (active != this || name == null || !name.matches("SLT2-[1-9][0-9]{5}") ||
                    known.containsKey(name) || known.size() >= 64) return;
            known.put(name, info);
            pending.add(info);
            resolveNext();
        });
    }

    @Override public void onServiceLost(NsdServiceInfo info) {
        MAIN.post(() -> {
            String name = info.getServiceName();
            if (active != this || known.remove(name) == null) return;
            changed(generation, name, "", 0);
        });
    }

    // 旧版 NSD 一次只能解析一个服务。
    private void resolveNext() {
        if (active != this || resolving) return;
        while (!pending.isEmpty()) {
            NsdServiceInfo info = pending.remove();
            String name = info.getServiceName();
            if (known.get(name) != info) continue;
            resolving = true;
            try {
                manager.resolveService(info, new NsdManager.ResolveListener() {
                    @Override public void onServiceResolved(NsdServiceInfo service) {
                        MAIN.post(() -> {
                            if (active != RoomDiscovery.this) return;
                            InetAddress ip = service.getHost();
                            if (Build.VERSION.SDK_INT >= 34) {
                                for (InetAddress candidate : service.getHostAddresses()) {
                                    if (candidate instanceof Inet4Address) {
                                        ip = candidate;
                                        break;
                                    }
                                }
                            }
                            if (known.get(name) == info && ip instanceof Inet4Address) {
                                changed(generation, name, ip.getHostAddress(), service.getPort());
                            }
                            resolving = false;
                            resolveNext();
                        });
                    }

                    @Override public void onResolveFailed(NsdServiceInfo service, int code) {
                        MAIN.post(() -> {
                            if (known.get(name) == info) known.remove(name);
                            resolving = false;
                            resolveNext();
                        });
                    }
                });
                return;
            } catch (IllegalArgumentException | IllegalStateException | SecurityException error) {
                resolving = false;
                known.remove(name);
                failed(generation);
            }
        }
    }

    @Override public void onStartDiscoveryFailed(String type, int code) { failed(generation); }
    @Override public void onRegistrationFailed(NsdServiceInfo info, int code) { failed(generation); }
    @Override public void onServiceRegistered(NsdServiceInfo info) {
        if (!info.getServiceName().matches("SLT2-[1-9][0-9]{5}")) failed(generation);
    }
    @Override public void onDiscoveryStarted(String type) {}
    @Override public void onDiscoveryStopped(String type) {}
    @Override public void onStopDiscoveryFailed(String type, int code) {}
    @Override public void onServiceUnregistered(NsdServiceInfo info) {}
    @Override public void onUnregistrationFailed(NsdServiceInfo info, int code) {}
}
