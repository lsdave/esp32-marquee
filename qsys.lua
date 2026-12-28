-- Q-SYS Text Controller with Message (text), Send and Clear (momentary buttons)
local host, port, key = "192.168.1.50", 4210, "CHANGE_ME"
local seconds = 0 -- automatic, or 1 to 300
local udp = UdpSocket.New()
udp:Open()
Controls.Send.EventHandler = function(button)
  if not button.Boolean then return end
  local msg = Controls.Message.String:gsub("[^ -~]", " "):sub(1,120)
  if #msg > 0 then
    udp:Send(host, port, key .. " " .. seconds .. " " .. msg)
  end
end
Controls.Clear.EventHandler = function(button)
  if button.Boolean then udp:Send(host, port, key .. " CLEAR") end
end
