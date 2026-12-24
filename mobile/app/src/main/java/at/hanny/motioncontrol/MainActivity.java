package at.hanny.motioncontrol;

import android.app.Activity;
import android.os.Bundle;
import android.webkit.*;
import android.view.*;
import android.widget.*;
import android.graphics.Color;
import android.net.Uri;
import android.app.AlertDialog;

public class MainActivity extends Activity {
    private WebView web;
    private UsbTransport usb;
    private static final String DEVICE_URL = "http://192.168.4.1/";
    private static final String DEMO = "file:///android_asset/index.html";
    private boolean showingDemo = true;
    private boolean usbMode = false;
    private String deviceHost = "192.168.4.1";

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(Color.rgb(16,20,22));
        if(android.os.Build.VERSION.SDK_INT>=30) {
            root.setOnApplyWindowInsetsListener((view,insets)-> {
                android.graphics.Insets a=insets.getInsets(android.view.WindowInsets.Type.systemBars()|android.view.WindowInsets.Type.displayCutout());
                view.setPadding(a.left,a.top,a.right,a.bottom);return insets;
            });
        }
        web = new WebView(this);
        web.setBackgroundColor(Color.rgb(16,20,22));
        web.getSettings().setJavaScriptEnabled(true);
        web.getSettings().setDomStorageEnabled(true);
        web.getSettings().setAllowFileAccessFromFileURLs(false);
        web.getSettings().setAllowUniversalAccessFromFileURLs(false);
        web.getSettings().setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        web.setWebViewClient(new WebViewClient() {
            @Override public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
                Uri u=request.getUrl();
                if(usbMode)return !(DEMO+"?transport=usb").equals(u.toString());
                return !("http".equals(u.getScheme()) && deviceHost.equals(u.getHost()) || DEMO.equals(u.toString()) || (DEMO+"?transport=usb").equals(u.toString()));
            }
            @Override public void onReceivedError(WebView view, WebResourceRequest r, WebResourceError error) {
                if(r.isForMainFrame()&&!showingDemo&&r.getUrl().getScheme().equals("http")) {
                    openDemo();
                    new AlertDialog.Builder(MainActivity.this).setTitle("ESP32 nicht erreichbar")
                        .setMessage("Bitte das passende WLAN und die IP-Adresse des Controllers prüfen.")
                        .setPositiveButton("OK",null).show();
                }
            }
        });
        root.addView(web,new LinearLayout.LayoutParams(-1,0,1));
        setContentView(root);
        usb = new UsbTransport(this,web,()->{showingDemo=false;usbMode=true;web.addJavascriptInterface(usb,"MotionUSB");web.loadUrl(DEMO+"?transport=usb");});
        web.addJavascriptInterface(new ConnectionBridge(),"MotionApp");
        openDemo();
    }
    public final class ConnectionBridge {
        @JavascriptInterface public void selectTransport(String mode,String ip) {
            runOnUiThread(()->{
                if(web==null||mode==null)return;
                switch(mode){
                case "direct":openDevice("192.168.4.1");break;
                case "router":
                    if(ip!=null&&isPrivateIPv4(ip)){
                        getPreferences(MODE_PRIVATE).edit().putString("routerIp",ip).apply();
                        openDevice(ip);
                    }else Toast.makeText(MainActivity.this,"Lokale IPv4-Adresse erforderlich",Toast.LENGTH_LONG).show();
                    break;
                case "usb":endCurrentControl();usb.choose();break;
                case "demo":openDemo();break;
                }
            });
        }
        @JavascriptInterface public void wifiSettings(){
            runOnUiThread(()->{endCurrentControl();startActivity(new android.content.Intent(android.provider.Settings.ACTION_WIFI_SETTINGS));});
        }
    }
    @Override public void onBackPressed(){
        if(!showingDemo){endCurrentControl();openDemo();}else super.onBackPressed();
    }
    private boolean isPrivateIPv4(String value){
        String[] parts=value.split("\\.",-1);if(parts.length!=4)return false;
        int[] p=new int[4];
        try{for(int i=0;i<4;i++){if(!parts[i].matches("[0-9]{1,3}"))return false;p[i]=Integer.parseInt(parts[i]);if(p[i]>255)return false;}}catch(Exception e){return false;}
        return p[0]==10 || p[0]==172 && p[1]>=16 && p[1]<=31 || p[0]==192 && p[1]==168;
    }
    private void endCurrentControl(){if(web!=null)web.evaluateJavascript("window.motionBackgroundStop && window.motionBackgroundStop()",null);}
    private void openDevice(String host){endCurrentControl();usbMode=false;if(usb!=null)usb.closePort();web.removeJavascriptInterface("MotionUSB");deviceHost=host;showingDemo=false;web.loadUrl("http://"+host+"/");}
    private void openDemo(){endCurrentControl();usbMode=false;if(usb!=null)usb.closePort();web.removeJavascriptInterface("MotionUSB");showingDemo=true;web.loadUrl(DEMO);}
    @Override protected void onStop(){endCurrentControl();super.onStop();}
    @Override protected void onDestroy(){if(usb!=null)usb.dispose();if(web!=null){web.destroy();web=null;}super.onDestroy();}
}
