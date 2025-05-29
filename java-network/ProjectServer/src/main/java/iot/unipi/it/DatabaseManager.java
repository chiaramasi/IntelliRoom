package iot.unipi.it;

import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.SQLException;
import java.sql.Statement;
import java.util.ArrayList;
import java.util.List;
import java.sql.PreparedStatement;
import java.sql.ResultSet;



 //Classe per rappresentare un dispositivo registrato.
class DeviceRegistration {
    String ip;
    String name;

   public DeviceRegistration(String ip, String name) {
       this.ip = ip;
       this.name = name;
   }

   public String getIp() {
       return ip;
   }

   public String getName() {
       return name;
   }
}




public class DatabaseManager {
       // Numero minimo richiesto di dispositivi
       private static final int REQUIRED_SENSORS = 2;
       private static final int REQUIRED_ACTUATORS = 2;

    private static final String JDBC_URL = "jdbc:mysql://localhost:3306/";
    private static final String DB_NAME = "smartroom";
    private static final String FULL_URL = JDBC_URL + DB_NAME;
    private static final String USER = "root";
    private static final String PASSWORD = "PASSWORD";

    public static void initializeDatabase() {
        try (Connection conn = DriverManager.getConnection(JDBC_URL, USER, PASSWORD)) {
            Statement stmt = conn.createStatement();
             // 1. Elimina il DB se esiste
            stmt.executeUpdate("DROP DATABASE IF EXISTS smartroom");
            System.out.println("Vecchio database eliminato.");

            stmt.executeUpdate("CREATE DATABASE IF NOT EXISTS " + DB_NAME);
            System.out.println("Database smartroom creato/verificato.");

            createTables();
        } catch (SQLException e) {
            System.err.println("Errore creazione database: " + e.getMessage());
        }
    }

    public static void createTables() {
        try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD)) {
            Statement stmt = conn.createStatement();

            String sqlDevices =
                "CREATE TABLE IF NOT EXISTS devices (" +
                "id INT AUTO_INCREMENT PRIMARY KEY," +
                "name VARCHAR(50) NOT NULL," +
                "type VARCHAR(50) NOT NULL," +
                "ipv6 VARCHAR(100) NOT NULL" +
                ");";

            String sqlLuminosity =
                "CREATE TABLE IF NOT EXISTS luminosity_data (" +
                "id INT AUTO_INCREMENT PRIMARY KEY," +
                "timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP," +
                "lux FLOAT" +
                ");";

            String sqlConsumption =
                "CREATE TABLE IF NOT EXISTS consumption_data (" +
                "id INT AUTO_INCREMENT PRIMARY KEY," +
                "timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP," +
                "power_Wh FLOAT" +
                ");";

            String sqlTemperature =
                "CREATE TABLE IF NOT EXISTS temperature_data(" +
                "id INT AUTO_INCREMENT PRIMARY KEY," +
                "timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP," +
                "temp_int_C FLOAT," +
                "temp_ext_C FLOAT," +
                "humid_ext_perc FLOAT" +
                ");";

            stmt.execute(sqlDevices);
            stmt.execute(sqlLuminosity);
            stmt.execute(sqlConsumption);
            stmt.execute(sqlTemperature);

            System.out.println(" Tabelle create/verificate.");
        } catch (SQLException e) {
            System.err.println(" Errore creazione tabelle: " + e.getMessage());
        }
    }

    public static void insertTempSensorData(float temp,float tempExt, float humidExt) {
      String sql = "INSERT INTO temperature_data(temp_int_C, temp_ext_C, humid_ext_perc) VALUES(?, ?, ?)";
      try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD);
            PreparedStatement pstmt = conn.prepareStatement(sql)) {

            pstmt.setFloat(1, temp);
            pstmt.setFloat(2, tempExt);
            pstmt.setFloat(3, humidExt);
            pstmt.executeUpdate();
        }   
        catch (SQLException e) {
            System.err.println(" Errore inserimento temperatura: " + e.getMessage());
        }
    }

    public static void insertLightSensorData(float lux) {
        String sql = "INSERT INTO luminosity_data(lux) VALUES(?)";
        try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD);
             PreparedStatement pstmt = conn.prepareStatement(sql)) {
            pstmt.setFloat(1, lux);
            pstmt.executeUpdate();
        } catch (SQLException e) {
            System.err.println("Errore inserimento luminosità: " + e.getMessage());
        }
    }

    public static void insertPowerSensorData(float power) {
        String sql = "INSERT INTO consumption_data(power_Wh) VALUES(?)";
        try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD);
             PreparedStatement pstmt = conn.prepareStatement(sql)) {
            pstmt.setFloat(1, power);
            pstmt.executeUpdate();
        } catch (SQLException e) {
            System.err.println("Errore inserimento consumo: " + e.getMessage());
        }
    }

    public static void insertDevice(String name, String type, String ipv6) {
        String sql = "INSERT INTO devices(name, type, ipv6) VALUES(?, ?, ?)";
        try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD);
             PreparedStatement pstmt = conn.prepareStatement(sql)) {
            pstmt.setString(1, name);
            pstmt.setString(2, type);
            pstmt.setString(3, ipv6);
            pstmt.executeUpdate();
        } catch (SQLException e) {
            System.err.println(" Errore inserimento device: " + e.getMessage());
        }
    }

    public static void main(String[] args) {
        initializeDatabase();
    }

    // recupera ip di un dispositivo per nome
    public static String getDeviceIpByName(String name) {
        String query = "SELECT ipv6 FROM devices WHERE name = ? LIMIT 1";
        try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD);
            PreparedStatement stmt = conn.prepareStatement(query)) {
            stmt.setString(1, name);
            ResultSet rs = stmt.executeQuery();
            if (rs.next()) {
                return rs.getString("ipv6");
            }
        } catch (SQLException e) {
            System.err.println("Database error: " + e.getMessage());
        }
        return null;
    }

    // conta il numero di dispositivi di un certo tipo
    public static int countDevicesByType(String type) {
        String query = "SELECT COUNT(*) AS count FROM devices WHERE type = ?";
        try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD);
             PreparedStatement stmt = conn.prepareStatement(query)) {
            stmt.setString(1, type);
            ResultSet rs = stmt.executeQuery();
            if (rs.next()) {
                return rs.getInt("count");
            }
        } catch (SQLException e) {
            System.err.println("Database error: " + e.getMessage());
        }
        return 0;
    }


    public static boolean allSensorsRegistered() {
        return countDevicesByType("sensor") >= REQUIRED_SENSORS;
    }
    
    public static boolean allActuatorsRegistered() {
        return countDevicesByType("actuator") >= REQUIRED_ACTUATORS;
    }
    


    // recupera gli indirizzi IP  e il nome di tutti i dispositivi di un certo tipo
    // grazie alla classe di appoggio definita sopra
    public static List<DeviceRegistration> getDevicesByType(String type) {
        List<DeviceRegistration> devices = new ArrayList<>();
        String query = "SELECT name, ipv6 FROM devices WHERE type = ?";
        try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD);
             PreparedStatement stmt = conn.prepareStatement(query)) {
            stmt.setString(1, type);
            ResultSet rs = stmt.executeQuery();
            while (rs.next()) {
                String name = rs.getString("name");
                String ip = rs.getString("ipv6");
                devices.add(new DeviceRegistration(ip, name));
            }
        } catch (SQLException e) {
            System.err.println("Database error: " + e.getMessage());
        }
        return devices;
    }
    
    //ritorna una lista di tutti i dispositivi registrati nel database
    public static List<DeviceRegistration> getAllDevices() {
        List<DeviceRegistration> devices = new ArrayList<DeviceRegistration>();
        String query = "SELECT name, ipv6 FROM devices";
        try (Connection conn = DriverManager.getConnection(FULL_URL, USER, PASSWORD);
             PreparedStatement stmt = conn.prepareStatement(query);
             ResultSet rs = stmt.executeQuery()) {
            while (rs.next()) {
                devices.add(new DeviceRegistration(rs.getString("ipv6"), rs.getString("name")));
            }
        } catch (SQLException e) {
            System.err.println("Database error: " + e.getMessage());
        }
        return devices;
    }
    


}
