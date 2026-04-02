function fetchData() {
    const xhr = new XMLHttpRequest();

    xhr.open("GET", "/data", true);

    xhr.onload = function () {
        const status = document.getElementById("status");

        if (!status) {
            console.error(" Element #status introuvable");
            return;
        }

        if (xhr.status === 200) {
            try {
                const data = JSON.parse(xhr.responseText);

                console.log(" Data reçue :", data);

                displayData(data);
                displayAlerts(data);
                decideAction(data);

                status.textContent = " Données reçues";
            } catch (e) {
                console.error(" Erreur JSON :", e);
                status.textContent = " Erreur JSON";
            }
        }
        else {
            console.error(" HTTP Error:", xhr.status);
            status.textContent = " Erreur " + xhr.status;
        }
    };

    xhr.onerror = function () {
        console.error(" Erreur réseau");
        const status = document.getElementById("status");
        if (status) status.textContent = " Erreur réseau";
    };

    xhr.send();
}

//  Données 
function displayData(data) {
    const container = document.getElementById("dataContainer");

    if (!container) {
        console.error(" dataContainer introuvable");
        return;
    }

    container.innerHTML = `
        <div class="col-md-4">
            <div class="card p-3 shadow">
                <h4> Température</h4>
                <p>${data.temperature ?? "--"} °C</p>
            </div>
        </div>

        <div class="col-md-4">
            <div class="card p-3 shadow">
                <h4> Pression</h4>
                <p>${data.pressure ?? "--"}</p>
            </div>
        </div>

        <div class="col-md-4">
            <div class="card p-3 shadow">
                <h4> Vibration</h4>
                <p>${data.vibration ?? "--"}</p>
            </div>
        </div>
    `;
}

//  Alertes visuelles
function displayAlerts(data) {
    const alertBox = document.getElementById("alertBox");

    if (!alertBox) {
        console.error(" alertBox introuvable");
        return;
    }

    let alerts = [];
    let color = "bg-success";

    if (data.temperature > 70) {
        alerts.push(" Température élevée !");
        color = "bg-danger";
    }

    if (data.vibration > 7) {
        alerts.push(" Vibration anormale !");
        color = "bg-warning";
    }

    if (data.pressure > 100) {
        alerts.push(" Pression élevée !");
        color = "bg-warning";
    }

    if (alerts.length === 0) {
        alerts.push(" Aucun problème détecté");
    }

    alertBox.innerHTML = `
        <div class="col-md-12">
            <div class="card p-3 ${color} text-white">
                <h4> Alertes</h4>
                <ul>
                    ${alerts.map(a => `<li>${a}</li>`).join("")}
                </ul>
            </div>
        </div>
    `;
}

// Action à déclencher
function decideAction(data) {
    const xhr = new XMLHttpRequest();

    const url = `/action?temp=${data.temperature}&vib=${data.vibration}&pres=${data.pressure}`;

    xhr.open("GET", url, true);

    xhr.onload = function () {
        if (xhr.status === 200) {
            try {
                const res = JSON.parse(xhr.responseText);
                displayAction(res.action);
            } catch (e) {
                console.error("JSON action error", e);
            }
        }
    };

    xhr.onerror = function () {
        console.error(" Erreur réseau action");
    };

    xhr.send();
}

//  Affichage Action
function displayAction(action) {
    const actionBox = document.getElementById("actionBox");

    if (!actionBox) {
        console.error(" actionBox introuvable");
        return;
    }

    let color = "bg-success";

    if (action.includes("ARRET")) color = "bg-danger";
    else if (action.includes("ALERTE")) color = "bg-warning";

    actionBox.innerHTML = `
        <div class="col-md-12">
            <div class="card p-3 ${color} text-white">
                <h4> Action</h4>
                <p>${action}</p>
            </div>
        </div>
    `;
}

// Actualisation automatique toutes les 5 secondes
setInterval(fetchData, 5000);
document.addEventListener("DOMContentLoaded", fetchData);