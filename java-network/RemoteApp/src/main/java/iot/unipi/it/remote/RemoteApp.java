package iot.unipi.it.remote;

import java.io.IOException;
import java.sql.*;
import java.util.ArrayList;
import java.util.List;
import java.util.Scanner;

import org.eclipse.californium.core.CoapClient;
import org.eclipse.californium.core.CoapResponse;
import org.eclipse.californium.core.coap.MediaTypeRegistry;
import org.json.simple.JSONObject;
import org.json.simple.parser.JSONParser;

/*import iot.unipi.it.remote.RemoteApp.LightSensorHandler;
import iot.unipi.it.remote.RemoteApp.PowerSensorHandler;
import iot.unipi.it.remote.RemoteApp.TempSensorHandler;*/

import org.eclipse.californium.core.CoapHandler;
import org.eclipse.californium.core.CoapObserveRelation;

public class RemoteApp {

    private static final String JDBC_URL = "jdbc:mysql://localhost:3306/smartroom";
    private static final String USER = "root";
    private static final String PASSWORD = "PASSWORD"; // cambialo col tuo

    public static void main(String[] args) throws IOException {
        Scanner scanner = new Scanner(System.in);

        while (true) {
            System.out.println("\n==== Remote Control Menu ====");
            System.out.println("1. Change ClimateActuator threshold");
            System.out.println("2. Change PowerActuator CONSUMPTION threshold");
            System.out.println("3. Change PowerActuator LIGHT threshold");
            System.out.println("4. Monitor all sensors in real time");
            System.out.println("5. Show all registered devices");
            System.out.println("6. Show ClimateActuator threshold");
            System.out.println("7. Show PowerActuator CONSUMPTION threshold");
            System.out.println("8. Show PowerActuator LIGHT threshold");
            System.out.println("9. Exit");
            System.out.print("Select an option: ");

            try {
                int choice = scanner.nextInt();
                scanner.nextLine();

                switch (choice) {
                    case 1 : 
					setThreshold(scanner, "ClimateActuator", "threshold-temp");
					 break;

                    case 2 :
					 setThreshold(scanner, "PowerActuator", "threshold-power");
					 break;

                    case 3 :
					 setThreshold(scanner, "PowerActuator", "threshold-lux");
					 break;

                    case 4 :  
					monitorAllSensors();
					 break;

                    case 5 : 
					showAllDevices();
					 break;

                    case 6:
                    showThreshold("ClimateActuator", "threshold-temp");
                    break;

                    case 7:
                    showThreshold("PowerActuator", "threshold-power");
                    break;

                    case 8:
                    showThreshold("PowerActuator", "threshold-lux");
                    break;

                    case 9:
                    System.out.println("Exiting...");
                    scanner.close();
                    System.exit(0);
                    break;

                    default : System.out.println("Invalid choice. Try again.");
                }
            } catch (Exception e) {
                System.out.println("Invalid input. Please try again.");
                scanner.nextLine();
            }
        }
    }


    private static void showThreshold(String name, String resourcePath) {
        String ip = getDeviceIpByName(name);
        if (ip == null) {
            System.out.println("No actuator named '" + name + "' found.");
            return;
        }
    
        String uri = "coap://[" + ip + "]:5683/" + resourcePath;
        CoapClient client = new CoapClient(uri);
        CoapResponse response = client.get();
    
        if (response != null) {
            try {
            int threshold = Integer.parseInt(response.getResponseText().trim());
            float realThreshold = threshold / 100.0f;
            System.out.printf("Soglia attuale per %s: %.2f\n", name, realThreshold);
            } catch (NumberFormatException e) {
                System.err.println("Risposta non valida: " + response.getResponseText());
            }
        } else {
            System.out.println("No response from actuator.");
        }
    }
    

    private static void setThreshold(Scanner scanner, String name, String resourcePath) {
        String ip = getDeviceIpByName(name);
        if (ip == null) {
            System.out.println("No actuator named '" + name + "' found.");
            return;
        }

        float thresholdFloat = -1f;
        while (thresholdFloat <= 0f) {
            System.out.print("Enter new threshold value (> 0): ");
            if (scanner.hasNextFloat()) {
                thresholdFloat = scanner.nextFloat();
                scanner.nextLine(); // consuma newline
                if (thresholdFloat <= 0f) {
                    System.out.println("The value must be greater than zero.");
                }
            } else {
                System.out.println("Invalid input. Please enter a numeric value.");
                scanner.nextLine(); // scarta input errato
            }
        }
    
        int threshold = (int)(thresholdFloat * 100);

        String uri = "coap://[" + ip + "]:5683/" + resourcePath;
        CoapClient client = new CoapClient(uri);
        CoapResponse response = client.post(String.valueOf(threshold), MediaTypeRegistry.TEXT_PLAIN);

        if (response != null) {
            System.out.println("Soglia aggiornata con successo a " + threshold + " per " + name);
        } else {
            System.out.println("No response from actuator.");
        }
    }
/*-----------monitoring dei sensori connettendosi alle risorse------------ */

    private static void monitorAllSensors() {
        // Creiamo array per mantenere traccia delle relazioni di osservazione
        List<CoapObserveRelation> relations = new ArrayList<CoapObserveRelation>();

        // Avvia osservazione per ciascun sensore
        relations.add(observeSensor("powerSensor", new PowerSensorHandler()));
        relations.add(observeSensor("lightSensor", new LightSensorHandler()));
        relations.add(observeSensor("tempSensor", new TempSensorHandler()));

        try {
            System.in.read();   // osserva i sensori per 30 secondi
        } catch (IOException e) {
            System.out.println("Interrupted.");
        }
	}




	// Metodo per avviare l'osservazione di un sensore
	private static CoapObserveRelation observeSensor(String name, CoapHandler handler) {
		String ip = getDeviceIpByName(name);
	
		if (ip == null) {
			System.out.println("No sensor named '" + name + "' found in DB.");
			return null;
		}
	
		String uri = "coap://[" + ip + "]:5683/monitoring";
		CoapClient client = new CoapClient(uri);
		CoapObserveRelation relation = client.observe(handler);
	
		System.out.println("Started observing " + name + " at " + ip);
		// restituisco la realzione per poterla inserire nell'array di sopra
		return relation;
	}
	


/*------------------------ handlers vari ------------------------ */

    private static String normalizeDecimalCommas(String payload) {
    // Sostituisce solo le virgole decimali nei numeri, senza toccare la virgola tra i campi
    return payload.replaceAll("(\\d+),(\\d+)", "$1.$2");
}



	public static class TempSensorHandler implements CoapHandler {
    @Override
    public void onLoad(CoapResponse response) {
        try {
            String payload = response.getResponseText();
            payload = normalizeDecimalCommas(payload);
            JSONObject json = (JSONObject) new JSONParser().parse(payload);

            float tempInt = Float.parseFloat(json.get("temp").toString()) / 100.0f;
            float tempExt = Float.parseFloat(json.get("temp_ext").toString()) / 100.0f;
            float humidExt = Float.parseFloat(json.get("humid_ext").toString()) / 100.0f;

            System.out.printf("[tempSensor] T_int=%.2f, T_ext=%.2f, H_ext=%.2f\n", tempInt, tempExt, humidExt);
        } catch (Exception e) {
            System.err.println("[tempSensor] Parsing failed: " + e.getMessage());
        }
    }

    @Override
    public void onError() {
        System.err.println("[tempSensor] Observation error");
    }
}




public static class LightSensorHandler implements CoapHandler {
    @Override
    public void onLoad(CoapResponse response) {
        try {
            String payload = response.getResponseText();
            //payload = normalizeDecimalCommas(payload);
            JSONObject json = (JSONObject) new JSONParser().parse(payload);
            float lux = Float.parseFloat(json.get("lux").toString())/ 100.0f;
            System.out.println("[lightSensor] Lux: " + lux);
        } catch (Exception e) {
            System.err.println("[lightSensor] Parsing failed: " + e.getMessage());
        }
    }

    @Override
    public void onError() {
        System.err.println("[lightSensor] Observation error");
    }
}





public static class PowerSensorHandler implements CoapHandler {
    @Override
    public void onLoad(CoapResponse response) {
        try {
            String payload = response.getResponseText();
            //payload = normalizeDecimalCommas(payload);
            JSONObject json = (JSONObject) new JSONParser().parse(payload);
            float power = Float.parseFloat(json.get("power").toString())/ 100.0f;
            System.out.println("[powerSensor] Power: " + power);
        } catch (Exception e) {
            System.err.println("[powerSensor] Parsing failed: " + e.getMessage());
        }
    }

    @Override
    public void onError() {
        System.err.println("[powerSensor] Observation error");
    }
}


/*------------------ fine handlers delle varie risorse ----------------- */
	
	// Mostra tutti i dispositivi registrati
    private static void showAllDevices() {
        String query = "SELECT name, type, ipv6 FROM devices";
        try (Connection conn = DriverManager.getConnection(JDBC_URL, USER, PASSWORD);
             PreparedStatement stmt = conn.prepareStatement(query);
             ResultSet rs = stmt.executeQuery()) {

            System.out.println("\nRegistered Devices:");
            while (rs.next()) {
                String name = rs.getString("name");
                String type = rs.getString("type");
                String ip = rs.getString("ipv6");
                System.out.println(" - Name: " + name + ", Type: " + type + ", IP: " + ip);
            }
        } catch (SQLException e) {
            System.err.println("DB error: " + e.getMessage());
        }
    }
	
	// Recupera l'indirizzo IP di un dispositivo per nome
    private static String getDeviceIpByName(String name) {
        String query = "SELECT ipv6 FROM devices WHERE name = ? LIMIT 1";
        try (Connection conn = DriverManager.getConnection(JDBC_URL, USER, PASSWORD);
             PreparedStatement stmt = conn.prepareStatement(query)) {
            stmt.setString(1, name);
            ResultSet rs = stmt.executeQuery();
            if (rs.next()) {
                return rs.getString("ipv6");
            }
        } catch (SQLException e) {
            System.err.println("DB error: " + e.getMessage());
        }
        return null;
    }
}
