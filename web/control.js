var Log = function(id) {
    this._id = id;
    this._element = document.getElementById(id);
}

Log.prototype = {
    info : function(message) { this._element.innerHTML += (message+"\n"); }
}

var log=null;

var isNumber = function(n) { return !isNaN(parseFloat(n)) && isFinite(n); }

var Number = function(id) {
    var controller = this;
    var element = document.getElementById(id);
    this._id = id;
    this._undo = [];
    this._redo = [];
    this._element = element;
    this._value = NaN;
    this._element.onchange = function(event) { controller.value = event.target.value; }
    var undo = document.getElementById(id+"_undo");
    if (undo == null) {
        undo = document.createElement("button");
        undo.setAttribute("id",id+"_undo");
        undo.innerHTML = "undo";
        element.parentElement.appendChild(undo);
    }
    if (undo != null) {
        undo.onclick = function(event) { controller.undo(); }
    }
    var redo = document.getElementById(id+"_redo");
    if (redo == null) {
        redo = document.createElement("button");
        redo.setAttribute("id",id+"_redo");
        redo.innerHTML = "redo";
        element.parentElement.appendChild(redo);
    }
    if (redo != null) {
        redo.onclick = function(event) { controller.redo(); }
    }

    controller.value = element.value;
}

Number.prototype = {
    get value() { return this._value; },
    set value(to) {
        if (this._undo.length == 0 || this._undo[this._undo.length-1] != this._value) {
            this._undo.push(this._value);
        }
        if (isNumber(to)) {
            this._value=parseFloat(to);
            this._element.classList.remove("invalid");
            log.info(this._id+"="+this._value);
        } else {
            this._element.classList.add("invalid");            
            log.info(this._id+" invalid.");
        }
    },
    undo : function() {
        if (this._undo.length > 0) {
            this._redo.push(this._value);
            this._value = this._undo.pop();
            this._element.value = this._value;
        }
    },
    redo : function() {
        if (this._redo.length > 0) {
            this._undo.push(this._value);
            this._value = this._redo.pop();
            this._element.value = this._value;
        }
    }
}

var powerChange = function(event) { log.info("power: " + (event.target.checked ? "on" : "off")); }

var kp = null;
var ki = null;
var kd = null;

var profileChange = function(event) { log.info("profile: " + (event.target.value)); }

var setup=function() {
    log=new Log("log");
    log.info("setup()");
    document.getElementById("power").onclick = powerChange;
    document.getElementById("profile").onchange = profileChange;    
    kp=new Number("kp");
    ki=new Number("ki");
    kd=new Number("kd");
}

document.addEventListener('DOMContentLoaded', setup, false);
