package iot.unipi.it.remote;

import java.io.IOException;
import java.sql.*;
import java.util.Scanner;

import org.eclipse.californium.core.CoapClient;
import org.eclipse.californium.core.CoapResponse;
import org.eclipse.californium.core.coap.MediaTypeRegistry;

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
            System.out.println("6. Exit");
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

                    case 6 : {
                        System.out.println("Exiting...");
                        scanner.close();
                        System.exit(0);
						break;
                    }

                    default : System.out.println("Invalid choice. Try again.");
                }
            } catch (Exception e) {
                System.out.println("Invalid input. Please try again.");
                scanner.nextLine();
            }
        }
    }

    private static void setThreshold(Scanner scanner, String name, String resourcePath) {
        String ip = getDeviceIpByName(name);
        if (ip == null) {
            System.out.println("No actuator named '" + name + "' found.");
            return;
        }

        System.out.print("Enter new threshold value: ");
        int threshold = scanner.nextInt();
        scanner.nextLine();

        String uri = "coap://[" + ip + "]:5683/" + resourcePath;
        CoapClient client = new CoapClient(uri);
        CoapResponse response = client.post(String.valueOf(threshold), MediaTypeRegistry.TEXT_PLAIN);

        if (response != null) {
            System.out.println("Soglia aggiornata con successo a " + threshold + " per " + name);
        } else {
            System.out.println("No response from actuator.");
        }
    }

    private static void monitorAllSensors() {
        String[] sensorNames = {"tempSensor", "lightsensor", "powerSensor"};
		for (String name : sensorNames) {
			String ip = getDeviceIpByName(name);

			// per debug
			if (ip == null) {
				System.out.println("No sensor named '" + name + "' found.");
				continue;
			}
			
			// tutte le risorse di monitoraggio sono su /monitoring
			String uri = "coap://[" + ip + "]:5683/monitoring";
			CoapClient client = new CoapClient(uri);
		
			client.observe(new org.eclipse.californium.core.CoapHandler() {
				@Override
				public void onLoad(CoapResponse response) {
					System.out.println("Update from " + name + ": " + response.getResponseText());
				}
		
				@Override
				public void onError() {
					System.out.println("Error observing " + name);
				}
			});
		
			System.out.println("Started observing " + name + " at " + ip);
		
        }

        try {
            System.in.read(); // per mantenere l’osservazione aperta
        } catch (IOException e) {
            System.out.println("Interrupted.");
        }
    }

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
