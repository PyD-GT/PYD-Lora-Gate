function updateCounter() {
    fetch("/api/count")
        .then(r => r.text())
        .then(t => document.getElementById("pos").innerHTML = t);
}

setInterval(updateCounter, 300);

function move() {
    let s = document.getElementById("steps").value;
    fetch("/api/move?steps=" + s);
}

function calibrate() {
    fetch("/api/calibrate");
}

function gotoPos() {
    let target = parseInt(document.getElementById("goto_pos").value);

    fetch("/api/count")
        .then(r => r.text())
        .then(current => {
            let diff = target - parseInt(current);
            fetch("/api/move?steps=" + diff);
        });
}
