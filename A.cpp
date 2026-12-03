#include <iostream>
#include <string>
#include <iomanip>
#include <exception>

using namespace std;

class BeamAlignmentException : public exception {
private:
    string faultDescription;

public:
    BeamAlignmentException(string desc) : faultDescription(desc) {}

    const char* what() const noexcept override {
        return faultDescription.c_str();
    }
};

template <typename T>
class TelemetryStream {
private:
    T values[3];
    int size;

public:
    TelemetryStream() : size(0) {}

    void push(T val) {
        if (size < 3) {
            values[size++] = val;
        }
    }

    T getMin() const {
        T minVal = values[0];
        for (int i = 1; i < size; i++) {
            if (values[i] < minVal) {
                minVal = values[i];
            }
        }
        return minVal;
    }
};

class GroundRectennaStation {
private:
    string stationCode;
    string region;

public:
    GroundRectennaStation(string code, string reg) : stationCode(code), region(reg) {}

    void confirmTargetLock() const {
        cout << "Downlink locked onto Ground Rectenna [" << stationCode << "] in " << region << "." << endl;
    }
};

class PhotovoltaicConcentrator {
private:
    double mirrorEfficiencyPct;

public:
    PhotovoltaicConcentrator(double efficiency) : mirrorEfficiencyPct(efficiency) {}

    void verifySolarCollection() const {
        if (mirrorEfficiencyPct < 80.0) {
            throw BeamAlignmentException("OPTICAL DEGRADATION: Solar concentrator efficiency below 80%.");
        }
        cout << "Solar concentrator mirrors operating at " << fixed << setprecision(1)
             << mirrorEfficiencyPct << "% efficiency." << endl;
    }
};

class SolarPowerSatellite {
protected:
    string satelliteID;
    bool beamingActive;

public:
    static int activeSatellites;

    SolarPowerSatellite(string id) : satelliteID(id), beamingActive(true) {
        activeSatellites++;
    }

    virtual ~SolarPowerSatellite() {
        activeSatellites--;
    }

    virtual void transmitEnergyReport() = 0;

    friend ostream& operator<<(ostream& out, const SolarPowerSatellite& sat) {
        out << "[SBSP: " << sat.satelliteID << " | Array: " << (sat.beamingActive ? "TRANSMITTING" : "STANDBY") << "]";
        return out;
    }
};

int SolarPowerSatellite::activeSatellites = 0;

class MicrowaveTransmitterModule : virtual public SolarPowerSatellite {
protected:
    double beamFrequencyGHz;

public:
    MicrowaveTransmitterModule(string id, double freq) : SolarPowerSatellite(id), beamFrequencyGHz(freq) {}

    void checkPhasedArray() {
        cout << "Phased-array transmitter [" << satelliteID << "] locked at " << beamFrequencyGHz << " GHz." << endl;
    }
};

class AttitudeControlModule : virtual public SolarPowerSatellite {
protected:
    double pointingErrorArcsec;

public:
    AttitudeControlModule(string id, double error) : SolarPowerSatellite(id), pointingErrorArcsec(error) {}

    void verifyGimbalLock() {
        if (pointingErrorArcsec > 2.5) {
            throw BeamAlignmentException("GIMBAL DRIFT FAULT: Beam pointing error exceeded 2.5 arcseconds.");
        }
        cout << "Control moment gyroscopes [" << satelliteID << "] pointing error: " << pointingErrorArcsec << " arcsec." << endl;
    }
};

class GeostationarySolarCollector : public MicrowaveTransmitterModule, public AttitudeControlModule {
private:
    PhotovoltaicConcentrator collector;
    GroundRectennaStation* targetRectenna;
    TelemetryStream<double> fluxDensityLog;
    double transmittedPowerGW;

public:
    GeostationarySolarCollector(string id, double freq, double error, double efficiency, GroundRectennaStation* rectenna, double powerGW)
        : SolarPowerSatellite(id),
          MicrowaveTransmitterModule(id, freq),
          AttitudeControlModule(id, error),
          collector(efficiency),
          targetRectenna(rectenna),
          transmittedPowerGW(powerGW) {
        fluxDensityLog.push(228.5);
        fluxDensityLog.push(219.0);
        fluxDensityLog.push(224.2);
    }

    ~GeostationarySolarCollector() {
        cout << "Satellite " << satelliteID << " microwave phased-array powered down." << endl;
    }

    bool operator>(const GeostationarySolarCollector& other) const {
        return this->transmittedPowerGW > other.transmittedPowerGW;
    }

    void transmitEnergyReport() override {
        cout << "\n--- Space-Based Solar Power Telemetry: " << *this << " ---" << endl;
        if (targetRectenna != nullptr) {
            targetRectenna->confirmTargetLock();
        }
        collector.verifySolarCollection();
        checkPhasedArray();
        verifyGimbalLock();
        cout << "Minimum Beam Flux Density: " << fixed << setprecision(1) << fluxDensityLog.getMin() << " W/m2" << endl;
        cout << "Continuous Power Delivered: " << setprecision(2) << transmittedPowerGW << " GW" << endl;
    }
};

int main() {
    GroundRectennaStation desertArray("RECTENNA-THAR-01", "South Asia Grid");

    GeostationarySolarCollector* sbspAlpha = new GeostationarySolarCollector("SBSP-HELIOS-01", 2.45, 1.1, 92.5, &desertArray, 2.40);
    GeostationarySolarCollector* sbspBeta = new GeostationarySolarCollector("SBSP-HELIOS-02", 5.80, 3.4, 88.0, &desertArray, 1.85);

    SolarPowerSatellite* orbitalGrid[2] = { sbspAlpha, sbspBeta };

    for (int i = 0; i < 2; i++) {
        try {
            orbitalGrid[i]->transmitEnergyReport();
        } catch (const BeamAlignmentException& e) {
            cout << "EXCEPTION CAUGHT -> " << e.what() << endl;
        }
    }

    if (*sbspAlpha > *sbspBeta) {
        cout << "\nOutput Comparison: SBSP-HELIOS-01 is delivering higher gigawatt load." << endl;
    }

    cout << "\nActive Solar Power Satellites: " << SolarPowerSatellite::activeSatellites << endl;

    for (int i = 0; i < 2; i++) {
        delete orbitalGrid[i];
    }

    cout << "Active Satellites After Shutdown: " << SolarPowerSatellite::activeSatellites << endl;

    return 0;
}
