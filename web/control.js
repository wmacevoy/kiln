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

function Switch(id,enabled,disabled,checked) {
    var element=document.getElementById(id);
    var controller=this;
    this._element = element;
    this._enabled = enabled;
    this._disabled = disabled;

    var label = document.createElement("label");
    for (var i=0; i<element.classList.length; ++i) {
        label.classList.add(element.classList.item(i));
    }
    label.classList.add("rb-switcher");

    var checkbox = document.createElement("input");
    checkbox.setAttribute("type","checkbox");
    checkbox.setAttribute("checked",checked);
    checkbox.setAttribute("id",id+"_input");
    checkbox.onclick = function(event) {
        controller.value = event.target.checked;
    }
    this._checkbox = checkbox;

    var i = document.createElement("i");
    label.appendChild(checkbox);
    label.appendChild(i);
    element.appendChild(label);

    var status = document.getElementById(id+"_status");
    if (status == null) {
        status = document.createElement("span");
        status.setAttribute("id",id+"_status");
        element.appendChild(status);
    }
    this._status = status;

    controller.value = checked;
}

Switch.prototype = {
    get value() {
        return this._checkbox.checked;
    },
    set value(to) {
        to = to ? true : false;
        this._checkbox.checked = to;
        this._status.innerHTML = to ? this._enabled : this._disabled;
    }
}

var power = null;

var kp = null;
var ki = null;
var kd = null;

var profileChange = function(event) { log.info("profile: " + (event.target.value)); }

var setup=function() {
    log=new Log("log");
    log.info("setup()");
    power = new Switch("power","on","off",false);
    kp=new Number("kp");
    ki=new Number("ki");
    kd=new Number("kd");
}

document.addEventListener('DOMContentLoaded', setup, false);
