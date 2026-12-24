package at.hanny.motioncontrol;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.PendingIntent;
import android.content.*;
import android.hardware.usb.*;
import android.os.Build;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import com.hoho.android.usbserial.driver.*;
import org.json.JSONObject;
import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/** USB host serial transport for the bundled controller UI. */
public final class UsbTransport {
    private static final String PERMISSION="at.hanny.motioncontrol.USB_PERMISSION";
    private final Activity activity;
    private final WebView web;
    private final UsbManager manager;
    private final Runnable connected;
    private final ExecutorService executor=Executors.newSingleThreadExecutor();
    private volatile UsbSerialPort port;
    private volatile UsbDeviceConnection deviceConnection;
    private volatile int generation;
    private UsbSerialDriver pending;
    private boolean registered;
    private int connectedDeviceId=-1;
    private final BroadcastReceiver receiver=new BroadcastReceiver() {
        @Override public void onReceive(Context context, Intent intent){
            String action=intent.getAction();
            UsbDevice device;
            if(Build.VERSION.SDK_INT>=33)device=intent.getParcelableExtra(UsbManager.EXTRA_DEVICE,UsbDevice.class);
            else device=intent.getParcelableExtra(UsbManager.EXTRA_DEVICE);
            if(PERMISSION.equals(action)){
                UsbSerialDriver driver=pending;pending=null;
                if(driver==null||device==null||device.getDeviceId()!=driver.getDevice().getDeviceId())return;
                if(intent.getBooleanExtra(UsbManager.EXTRA_PERMISSION_GRANTED,false))open(driver);
                else show("USB-Berechtigung wurde nicht erteilt.");
            }else if(UsbManager.ACTION_USB_DEVICE_DETACHED.equals(action)&&device!=null&&device.getDeviceId()==connectedDeviceId){
                closePort(); // UI remains in USB mode; status heartbeat turns red.
            }
        }
    };
    public UsbTransport(Activity a,WebView w,Runnable onConnected){
        activity=a;web=w;connected=onConnected;manager=(UsbManager)a.getSystemService(Context.USB_SERVICE);
        IntentFilter filter=new IntentFilter(PERMISSION);filter.addAction(UsbManager.ACTION_USB_DEVICE_DETACHED);
        if(Build.VERSION.SDK_INT>=33)a.registerReceiver(receiver,filter,Context.RECEIVER_NOT_EXPORTED);
        else a.registerReceiver(receiver,filter);
        registered=true;
    }
    public void choose(){
        closePort();
        if(manager==null){show("Dieses Gerät bietet keinen USB-Host-Zugriff.");return;}
        List<UsbSerialDriver> devices=UsbSerialProber.getDefaultProber().findAllDrivers(manager);
        if(devices.isEmpty()){show("Kein unterstützter USB-Seriell-Adapter gefunden. ESP32 mit einem USB-Datenkabel/OTG-Adapter verbinden.");return;}
        if(devices.size()==1){request(devices.get(0));return;}
        String[] names=new String[devices.size()];
        for(int i=0;i<names.length;i++){UsbDevice d=devices.get(i).getDevice();names[i]=String.format("%s · %04x:%04x",d.getProductName()==null?"USB-Seriell":d.getProductName(),d.getVendorId(),d.getProductId());}
        new AlertDialog.Builder(activity).setTitle("ESP32 USB-Gerät").setItems(names,(di,i)->request(devices.get(i))).setNegativeButton("Abbrechen",null).show();
    }
    private void request(UsbSerialDriver driver){
        if(manager.hasPermission(driver.getDevice())){open(driver);return;}
        pending=driver;
        PendingIntent pi=PendingIntent.getBroadcast(activity,0,new Intent(PERMISSION).setPackage(activity.getPackageName()),PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
        manager.requestPermission(driver.getDevice(),pi);
    }
    private void open(UsbSerialDriver driver){
        UsbDeviceConnection dc=null; UsbSerialPort p=null;
        try{
            dc=manager.openDevice(driver.getDevice());if(dc==null)throw new IllegalStateException("USB-Gerät konnte nicht geöffnet werden");
            p=driver.getPorts().get(0);p.open(dc);p.setParameters(115200,8,UsbSerialPort.STOPBITS_1,UsbSerialPort.PARITY_NONE);
            // Do not toggle DTR/RTS: ESP32 boards can use those lines for boot/reset.
            deviceConnection=dc;port=p;connectedDeviceId=driver.getDevice().getDeviceId();generation++;
            connected.run();
        }catch(Exception e){
            if(p!=null)try{p.close();}catch(Exception ignored){}
            if(dc!=null)try{dc.close();}catch(Exception ignored){}
            show("USB konnte nicht geöffnet werden: "+e.getMessage());
        }
    }
    private void show(String s){new AlertDialog.Builder(activity).setTitle("USB-Verbindung").setMessage(s).setPositiveButton("OK",null).show();}
    @JavascriptInterface public void send(String id,String path,String body,boolean post){
        if(id==null||!id.matches("[0-9]{1,12}")||path==null||!path.matches("/api/[A-Za-z0-9/]+")||body==null||body.length()>1800||body.indexOf('\t')>=0||body.indexOf('\n')>=0||body.indexOf('\r')>=0)return;
        final int g=generation;
        executor.execute(()->{
            if(g!=generation){reply(g,id,503,"USB-Verbindung gewechselt");return;}
            UsbSerialPort p=port;if(p==null){reply(g,id,503,"USB nicht verbunden");return;}
            try{
                p.write(("@"+id+"\t"+(post?"POST":"GET")+"\t"+path+"\t"+body+"\n").getBytes(StandardCharsets.UTF_8),300);
                long deadline=android.os.SystemClock.elapsedRealtime()+(path.equals("/api/status")?1300:4500);
                byte[] buf=new byte[2048];ByteArrayOutputStream line=new ByteArrayOutputStream();
                while(android.os.SystemClock.elapsedRealtime()<deadline&&g==generation){
                    int n=p.read(buf,150);
                    for(int i=0;i<n;i++){
                        if(buf[i]=='\n'){
                            String frame=new String(line.toByteArray(),StandardCharsets.UTF_8).trim();line.reset();
                            String prefix="@"+id+"\t";
                            if(frame.startsWith(prefix)){int k=frame.indexOf('\t',prefix.length());if(k>0){int code=Integer.parseInt(frame.substring(prefix.length(),k));reply(g,id,code,frame.substring(k+1));return;}}
                        }else if(line.size()<65536)line.write(buf[i]);else line.reset();
                    }
                }
                reply(g,id,504,"ESP32 antwortet nicht über USB");
            }catch(Exception e){reply(g,id,503,"USB-Verbindung unterbrochen");}
        });
    }
    private void reply(int g,String id,int status,String body){
        activity.runOnUiThread(()->{if(g==generation)web.evaluateJavascript("window.motionUsbReply && window.motionUsbReply("+JSONObject.quote(id)+","+status+","+JSONObject.quote(body)+")",null);});
    }
    public void closePort(){
        generation++;pending=null;connectedDeviceId=-1;
        UsbSerialPort p=port;port=null;UsbDeviceConnection dc=deviceConnection;deviceConnection=null;
        if(p!=null)try{p.close();}catch(Exception ignored){}
        if(dc!=null)try{dc.close();}catch(Exception ignored){}
    }
    public void dispose(){closePort();if(registered){activity.unregisterReceiver(receiver);registered=false;}executor.shutdownNow();}
}
