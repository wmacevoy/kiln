package com.permucode.kiln;

import android.app.Activity;
import android.content.Intent;
import android.support.v7.app.AppCompatActivity;
import android.os.Bundle;
import android.util.Log;

import app.akexorcist.bluetotohspp.library.BluetoothSPP;
import app.akexorcist.bluetotohspp.library.BluetoothState;
import app.akexorcist.bluetotohspp.library.DeviceList;

interface Rx {
    void rx(String message);
}

public class MainActivity extends AppCompatActivity {

    private BluetoothSPP _bluetooth;
    BluetoothSPP bluetooth() {
        if (_bluetooth == null) {
            synchronized(this) {
                if (_bluetooth == null) {
                    _bluetooth = new BluetoothSPP(this);
                }
            }
        }
        return _bluetooth;
    }

    void startService() {
        bluetooth().startService(BluetoothState.DEVICE_OTHER);
    }

    void stopService() {
        bluetooth().stopService();
    }

    void choose() {
        Intent intent = new Intent(getApplicationContext(), DeviceList.class);
        startActivityForResult(intent, BluetoothState.REQUEST_CONNECT_DEVICE);
    }

    void tx(String data) {
        bluetooth().send(data,false);
    }

    void tx(String data, final Rx rx) {
        bluetooth().setOnDataReceivedListener(new BluetoothSPP.OnDataReceivedListener() {
            public void onDataReceived(byte[] data, String message) {
                rx.rx(message);
            }
        });
    }

    @Override
    public void onActivityResult(int requestCode, int resultCode, Intent data) {
        if(requestCode == BluetoothState.REQUEST_CONNECT_DEVICE) {
            if(resultCode == Activity.RESULT_OK)
                bluetooth().connect(data);
        } else if(requestCode == BluetoothState.REQUEST_ENABLE_BT) {
            if(resultCode == Activity.RESULT_OK) {
                bluetooth().setupService();
                bluetooth().startService(BluetoothState.DEVICE_ANDROID);
                setup();
            } else {
                // Do something if user doesn't choose any device (Pressed back)
            }
        }
    }

    Rx logger = new Rx() {
        public void rx(String message) {
            Log.i("kiln","rx: " + message);
        }
    };

    void setup() {
        tx("help\n",logger);
    }

    boolean enabled = true;

    boolean available() {
        return bluetooth().isBluetoothAvailable();
    }


    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);
    }

    @Override
    protected void onStart() {
        super.onStart();
        enabled = available();
        Log.i("start",enabled ? "enabled" : "disabled");
    }

}
