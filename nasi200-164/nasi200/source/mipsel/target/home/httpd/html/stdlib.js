var HelpOptionsVar = "width=480,height=420,scrollbars,toolbar,resizable,dependent=yes";
var GlossOptionsVar = "width=420,height=180,scrollbars,toolbar,resizable,dependent=yes";
var bigsub   = "width=580,height=480,scrollbars,menubar,resizable,status,dependent=yes";
var jobsub   = "width=500,height=400,scrollbars,menubar,resizable,status,dependent=yes";

var smallsub = "width=440,height=320,scrollbars,resizable,dependent=yes";
var sersub   = "width=500,height=380,scrollbars,resizable,status,dependent=yes";
var memsub   = "width=630,height=320,scrollbars,menubar,resizable,status,dependent=yes";
var helpWinVar = null;
var glossWinVar = null;
var datSubWinVar = null;
var ValidStr = 'abcdefghijklmnopqrstuvwxyz-';
var hex_str = "ABCDEFabcdef0123456789";

function changeTab(url)
{
	location.href=url;

}
function showMsg()
{
	var msgVar=document.forms[0].message.value;
	if (msgVar.length > 1) 
		alert(msgVar);
}

function closeWin(win_var)
{
	if   ((win_var != null) && (win_var.closed == false)) 
			win_var.close();
}

function openHelpWin(file_name)
{
   helpWinVar = window.open(file_name,'help_win',HelpOptionsVar);
   if (helpWinVar.focus)
		setTimeout('helpWinVar.focus()',200);
}

function openGlossWin()
{
	glossWinVar = window.open('','gloss_win',GlossOptionsVar);
	if (glossWinVar.focus)
		setTimeout('glossWinVar.focus()',200);
}

function openDataSubWin(filename,win_type)
{
	closeWin(datSubWinVar);
	datSubWinVar = window.open(filename,'datasub_win',win_type);
	if (datSubWinVar.focus)
		setTimeout('datSubWinVar.focus()',200); 
}

function closeSubWins()
{
	closeWin(helpWinVar);
	closeWin(glossWinVar);
	closeWin(datSubWinVar);
}

function checkBlank(fieldObj, fname)
{
	var msg = "";
	if (fieldObj.value.length < 1)
		msg = addstr(msg_blank,fname);
	return msg;
}

function checkNoBlanks(fObj, fname)
{
	var space = " ";
 	if (fObj.value.indexOf(space) >= 0 )
			return msg_space;
	else return "";
}

function checkValid(text_input_field, field_name, Valid_Str, max_size, mustFill)
{
	var error_msg= "";
	var size = text_input_field.value.length;
	var str = text_input_field.value;

	if ((mustFill) && (size != max_size) )
		error_msg = addstr(msg_blank_in,field_name);
 	for (var i=0; i < size; i++)
  	{
    	if (!(Valid_Str.indexOf(str.charAt(i)) >= 0))
    	{
			error_msg = addstr(msg_invalid,field_name,Valid_Str);
			break;
    	}
  	}
  	return error_msg;
}

function checkInvalid(text_input_field, field_name, InvalidStr)
// check that no chars in "InvalidStr" appear in input
{
	var str = text_input_field.value;

  for (var i=0; i < InvalidStr.length; i++)
  {
    if (str.indexOf(InvalidStr.charAt(i)) >= 0)
    {
 			alert("\nInvalid character or characters in " + field_name +
			"\nThe following characters are not allowed:\n" + InvalidStr);
			return false;
    }
  }
  return true;
}


function checkInt(text_input_field, field_name, min_value, max_value, required)
// NOTE: Doesn't allow negative numbers, required is true/false
{
	var str = text_input_field.value;
	var error_msg= "";
	

	if (text_input_field.value.length==0) // blank
	{
		if (required)
			error_msg = addstr(msg_blank,field_name);
	}
	else // not blank, check contents
	{
		if(str=="08"||str=="09")
			return "";
		for (var i=0; i < str.length; i++)
		{
			if ((str.charAt(i) < '0') || (str.charAt(i) > '9'))
				error_msg = addstr(msg_check_invalid,field_name);
		}
		if (error_msg.length < 2) // don't parse if invalid
		{

			var int_value = parseInt(str);
			if (int_value < min_value)
				error_msg = addstr(msg_greater,field_name,(min_value - 1));
			if (int_value > max_value)
				error_msg = addstr(msg_less,field_name,(max_value + 1));
		}
	}
	if (error_msg.length > 1)
		error_msg = error_msg + "\n";
	return(error_msg);
}

function search_string(s_string, sub_string)
{
	var i=0, j;
	var first_char = sub_string.charAt(0);
	var sub_length = sub_string.length;
	
	while (i < s_string.length)
	{
		if (s_string.charAt(i) == first_char)
		{
			j = 0;
			while ((j < sub_length) && (s_string.charAt(i+j) == sub_string.charAt(j)))
					j++;
			if (j == sub_length) // all chars match
				return(i); // match starts at i
		}
		i++;
	}
	return -1; // not found
}

function getRadioCheckedValue(radio_object)
{
	var size = radio_object.length;
	
	for (var i = 0; i < size; i++)
	{
		if (radio_object[i].checked == true)
			return(radio_object[i].value)
	}
	return (radio_object[0].value); // first value if nothing checked
}

function getRadioIndex(radio_object, checked_value)  
{
	var size = radio_object.length;
	
	for (var i = 0; i < size; i++)
	{
		if (radio_object[i].value == checked_value)
			return  i;
	}

	return  0;   // if no match
}

function getSelIndex(sel_object, sel_text)
{
	if (sel_text.length == 0)
		return -1;   //  Nothing may be valid. e.g. New SAP contain errors & returned.
	var size = sel_object.options.length;
	for (var i = 0; i < size; i++)
	{
		if (sel_object.options[i].text == sel_text)
			return(i);
	}
	return -1;  // if no match
}

function getSelValIndex(sel_object, sel_text)
{
	if (sel_text.length == 0)
		return -1;   //  Nothing may be valid. e.g. New SAP contain errors & returned.
	var size = sel_object.options.length;
	for (var i = 0; i < size; i++)
	{
		if (sel_object.options[i].value == sel_text)
			return(i);
	}
	return -1;  // if no match
}

function checkIpValue(ip1,ip2,ip3,ip4,min1,max1,min2,max2,min3,max3,min4,max4,flag,msg)
{
	var error_msg = "";

	error_msg=checkInt(ip1,msg,min1,max1,flag);
	if(error_msg.length>0)
		return error_msg;
	error_msg=checkInt(ip2,msg,min2,max2,flag);
	if(error_msg.length>0)
		return error_msg;
	error_msg=checkInt(ip3,msg,min3,max3,flag);
	if(error_msg.length>0)
		return error_msg;
	error_msg=checkInt(ip4,msg,min4,max4,flag);
	if(error_msg.length>0)
		return error_msg;
		
	return error_msg;
}

function makeStr(strchar, strSize)
{
	var newStr = "";
	for (var i = 0; i < strSize; i++)
		newStr+= strchar;
	return newStr;
}

function ignoreSpaces(string)
{
       var temp = "";
       var first=1;
       
       string = '' + string;
       splitstring = string.split(" ");
       for(i = 0; i < splitstring.length; i++)
            if(splitstring[i]!=""){
                if(first==1){
                      if(splitstring[i]!=" "){
                          temp=splitstring[i];
                          first=0;
                      }
                }          
               else
                      temp = temp +  " " + splitstring[i];
            }          
       return temp;
}

function ignoreAllSpaces(string)
{
       var temp = "";
       var first=1;
       
       string = '' + string;
       splitstring = string.split(" ");
       for(i = 0; i < splitstring.length; i++){
            if(splitstring[i]!=" "){
               temp = temp + splitstring[i];
            }     
		}       
      
       return temp;
}
//////////////////////////////////////////////////////////////////


/* [Pie Chart] */
function dw(message)
{ document.write(message); }

function isIE()
{
 if(navigator.appName.indexOf("Microsoft Internet Explorer") != -1)
 return true;
 else return false;
}

function isNS()
{
 if(navigator.appName.indexOf("Netscape") != -1)
 return true;
 else return false;
}

function isFire()
{
  if(navigator.userAgent.indexOf("Firefox") >= 0)
  {
	  return true;
  }
  else {
	  return false;
  }
}

function isMoz()
{
  if(navigator.userAgent.indexOf("Mozilla") >= 0)
  {
	  return true;
  }
  else {
	  return false;
  }
}

function isOpera()
{
  if(navigator.userAgent.indexOf("Opera") >= 0)
  {
	  return true;
  }
  else {
	  return false;
  }
}

function isOld()
{
  if(!document.getElementById)
  {
     document.getElementById = function(element)
     { return eval("document.all." + element); }
  }
}


// Pie for IE
function makeVMLCanvas(id, pixelWidth, pixelHeight) {
    var vml = document.createElement("v:group");
    vml.setAttribute("id", id);
    vml.style.width = pixelWidth + "px";
    vml.style.height = pixelHeight + "px";
    vml.setAttribute("coordsize", pixelWidth + " " + pixelHeight);

	var rect = document.createElement("v:rect");
    rect.style.width = pixelWidth + "px";
    rect.style.height = pixelHeight + "px";
    vml.appendChild(rect);

	return vml;
}

function pieChartIE(canvas, data, cx, cy, r, colors, labels, lx, ly) {
    if (typeof canvas == "string") canvas = document.getElementById(canvas);
    var total = 0;
    for(var i = 0; i < data.length; i++) total += data[i];
    var angles = []
    for(var i = 0; i < data.length; i++) angles[i] = data[i]/total*360;
    startangle = 90;
    for(var i = 0; i < data.length; i++) {
        var sa = Math.round(startangle * 65535);
        var a = -Math.round(angles[i] * 65536);
        var wedge = document.createElement("v:shape");
        var path = "M " + cx + " " + cy +
            " AE " + cx + " " + cy + " " +
            r + " " + r + " " +
            sa + " " + a +
            " X E";
        wedge.setAttribute("path", path);
        wedge.setAttribute("fillcolor", colors[i]);
        wedge.setAttribute("strokeweight", "2px");

		wedge.style.position = "absolute";
        wedge.style.width = canvas.style.width;
        wedge.style.height = canvas.style.height;

        canvas.appendChild(wedge);

        startangle -= angles[i];

		var icon = document.createElement("v:rect");
		icon.style.left = lx + "px";
        icon.style.top = (ly+i*30) + "px";
        icon.style.width = "20px";
        icon.style.height = "20px";
        icon.setAttribute("fillcolor", colors[i]);
        icon.setAttribute("stroke", "black");
        icon.setAttribute("strokeweight", "2");
        canvas.appendChild(icon);

		var label = document.createElement("div");
        label.appendChild(document.createTextNode(labels[i]));
        label.style.position = "absolute";
        label.style.left = (lx + 30) + "px";
        label.style.top = (ly + 30*i + 3) + "px";
        label.style.fontFamily = "Arial,Helvetica,sans-serif";
        label.style.fontSize = "14px";
        canvas.appendChild(label);
    }
}


// Pie for Firefox(Mozila) or Opera
function makeCanvas(id, width, height) {
    var canvas = document.createElement("canvas");
    canvas.id = id;
    canvas.width = width;
    canvas.height = height;
    return canvas;
}

function pieChartMO(canvas, data, cx, cy, r, colors, labels, lx, ly) {
    if (typeof canvas == "string") canvas = document.getElementById(canvas);

    var g = canvas.getContext("2d");

    g.lineWidth = 2;
    g.strokeStyle = "black";
    
    var total = 0;
    for(var i = 0; i < data.length; i++) total += data[i];
    
    var angles = []
    for(var i = 0; i < data.length; i++) angles[i] = data[i]/total*Math.PI*2;
    
    startangle = -Math.PI/2;
    for(var i = 0; i < data.length; i++) {
        var endangle = startangle + angles[i];
        
        g.beginPath();
        g.moveTo(cx,cy);
        g.arc(cx,cy,r,startangle, endangle, false); 
        g.closePath();
        g.fillStyle = colors[i];
        g.fill(); 
        g.stroke(); 

        startangle = endangle;

        g.fillRect(lx, ly+30*i, 20, 20);
        g.strokeRect(lx, ly+30*i, 20, 20);

        var label = document.createElement("div");
        label.style.position = "absolute";
        label.style.left = (canvas.offsetLeft + lx+30)+"px";
        label.style.top = (canvas.offsetTop+ly+30*i + 15) +"px";
        label.style.fontFamily = "Arial,Helvetica,sans-serif";
        label.style.fontSize = "14px";
        label.appendChild(document.createTextNode(labels[i]));
        document.body.appendChild(label);
    }
}

function dw(message)
{ document.write(message); }





