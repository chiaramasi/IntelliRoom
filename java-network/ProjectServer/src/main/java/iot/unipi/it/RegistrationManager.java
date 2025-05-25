package iot.unipi.it;

import java.util.ArrayList;
//import java.util.Collections;
import java.util.List;

 //Singleton che tiene traccia dei dispositivi registrati
 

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


public class RegistrationManager {
    // Numero minimo richiesto di dispositivi
    private static final int REQUIRED_SENSORS = 3;
    private static final int REQUIRED_ACTUATORS = 2;

    // Liste dei dispositivi registrati
    private final List<DeviceRegistration> sensors = new ArrayList<DeviceRegistration>();
    private final List<DeviceRegistration> actuators = new ArrayList<DeviceRegistration>();

    // Costruzione istanza 
    // Singleton instance
    private static final RegistrationManager instance = new RegistrationManager();
    // Costruttore privato per il pattern Singleton
    private RegistrationManager() {}
    // Metodo statico per accedere all’unica istanza
    public static RegistrationManager getInstance() {
        return instance;
    }

    /**
     * Registra un sensore solo se il suo indirizzo IP non è già presente.
     */
    public synchronized void registerSensor(String name, String ip) {
        // Controlla se l’IP è già registrato tra i sensori
        boolean alreadyRegistered = false;
        for (DeviceRegistration d : sensors) {
            if (d.getIp().equals(ip)) {
                alreadyRegistered = true;
                break;
            }
        }
    
        // Se l’IP non è già presente, aggiungi il nuovo sensore
        if (!alreadyRegistered) {
            sensors.add(new DeviceRegistration(ip, name));
        }
    }
    

    /**
     * Registra un attuatore solo se il suo indirizzo IP non è già presente.
     */
    public synchronized void registerActuator(String name, String ip) {
        // Controlla se l’IP è già presente tra gli attuatori
        boolean alreadyRegistered = false;
        for (DeviceRegistration d : actuators) {
            if (d.getIp().equals(ip)) {
                alreadyRegistered = true;
                break;
            }
        }
    
        // Se non è già registrato, aggiungilo
        if (!alreadyRegistered) {
            actuators.add(new DeviceRegistration(ip, name));
        }
    }
    


    /**
     * Restituisce true se tutti i sensori richiesti sono stati registrati.
     */
    public synchronized boolean allSensorsRegistered() {
        return sensors.size() >= REQUIRED_SENSORS;
    }

    /**
     * Restituisce true se tutti gli attuatori richiesti sono stati registrati.
     */
    public synchronized boolean allActuatorsRegistered() {
        return actuators.size() >= REQUIRED_ACTUATORS;
    }

    /**
     * Restituisce la lista dei sensori 
     */
    public synchronized List<DeviceRegistration> getSensors() {
    // Crea una nuova lista e copia i riferimenti ai sensori registrati
    List<DeviceRegistration> copy = new ArrayList<DeviceRegistration>();
    for (DeviceRegistration d : sensors) {
        copy.add(d);
    }
    return copy;
    }


    public synchronized List<DeviceRegistration> getActuators() {
        // Crea una nuova lista e copia i riferimenti ai sensori registrati
        List<DeviceRegistration> copy = new ArrayList<DeviceRegistration>();
        for (DeviceRegistration d : actuators) {
            copy.add(d);
        }
        return copy;
        }


    /**
     * Restituisce una stringa con lo stato della registrazione.
     */
    public synchronized String getStatus() {
        return String.format("Sensors: %d/%d, Actuators: %d/%d",
                sensors.size(), REQUIRED_SENSORS,
                actuators.size(), REQUIRED_ACTUATORS);
    }
}
