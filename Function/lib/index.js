"use strict";
var __createBinding = (this && this.__createBinding) || (Object.create ? (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    var desc = Object.getOwnPropertyDescriptor(m, k);
    if (!desc || ("get" in desc ? !m.__esModule : desc.writable || desc.configurable)) {
      desc = { enumerable: true, get: function() { return m[k]; } };
    }
    Object.defineProperty(o, k2, desc);
}) : (function(o, m, k, k2) {
    if (k2 === undefined) k2 = k;
    o[k2] = m[k];
}));
var __setModuleDefault = (this && this.__setModuleDefault) || (Object.create ? (function(o, v) {
    Object.defineProperty(o, "default", { enumerable: true, value: v });
}) : function(o, v) {
    o["default"] = v;
});
var __importStar = (this && this.__importStar) || (function () {
    var ownKeys = function(o) {
        ownKeys = Object.getOwnPropertyNames || function (o) {
            var ar = [];
            for (var k in o) if (Object.prototype.hasOwnProperty.call(o, k)) ar[ar.length] = k;
            return ar;
        };
        return ownKeys(o);
    };
    return function (mod) {
        if (mod && mod.__esModule) return mod;
        var result = {};
        if (mod != null) for (var k = ownKeys(mod), i = 0; i < k.length; i++) if (k[i] !== "default") __createBinding(result, mod, k[i]);
        __setModuleDefault(result, mod);
        return result;
    };
})();
var __importDefault = (this && this.__importDefault) || function (mod) {
    return (mod && mod.__esModule) ? mod : { "default": mod };
};
Object.defineProperty(exports, "__esModule", { value: true });
exports.sendSensorNotificationCron = exports.sendNotificationOnModeChange = exports.sendDiscordNotificationOnUpdate = void 0;
const database_1 = require("firebase-functions/v2/database");
const scheduler_1 = require("firebase-functions/v2/scheduler");
const admin = __importStar(require("firebase-admin"));
const axios_1 = __importDefault(require("axios"));
const params_1 = require("firebase-functions/params");
admin.initializeApp();
// Three Discord webhook URLs for different purposes
const DISCORD_WEBHOOK_AUTO = (0, params_1.defineString)("DISCORD_WEBHOOK_AUTO"); // Webhook 1: Auto mode notifications
const DISCORD_WEBHOOK_MANUAL = (0, params_1.defineString)("DISCORD_WEBHOOK_MANUAL"); // Webhook 2: Manual mode notifications
const DISCORD_WEBHOOK_SENSOR = (0, params_1.defineString)("DISCORD_WEBHOOK_SENSOR"); // Webhook 3: Sensor notifications (any mode)
function formatBangkokNow() {
    const tz = "Asia/Bangkok";
    const now = new Date();
    const date = new Intl.DateTimeFormat("en-GB", { timeZone: tz, day: "2-digit", month: "2-digit", year: "numeric" }).format(now);
    const time = new Intl.DateTimeFormat("en-GB", { timeZone: tz, hour12: false, hour: "2-digit", minute: "2-digit" }).format(now);
    return `${date} • ${time}`;
}
/**
 * Sends Discord notification when relay status changes (Webhook 1 for auto mode, Webhook 2 for manual mode)
 */
exports.sendDiscordNotificationOnUpdate = (0, database_1.onValueUpdated)({
    ref: "/{floor}/relay_status",
    region: "asia-southeast1",
    timeoutSeconds: 60,
    memory: "256MiB",
}, async (event) => {
    const functionStart = Date.now();
    console.log("�� Function triggered:", {
        floor: event.params.floor,
        timestamp: new Date().toISOString(),
        eventId: event.id || "unknown"
    });
    try {
        const floor = event.params.floor;
        const before = event.data.before.val();
        const after = event.data.after.val();
        console.log("📊 Data received:", {
            floor,
            before: before || "null",
            after: after || "null",
            hasValidData: !!(before && after)
        });
        if (!after) {
            console.log("⚠️ No 'after' data found, skipping...");
            return;
        }
        if (!before) {
            console.log("⚠️ No 'before' data found, treating as initial state");
        }
        // Read relay_mode
        console.log(`�� Reading relay_mode for ${floor}...`);
        const relayModeSnapshot = await admin.database()
            .ref(`/${floor}/relay_mode`).once("value");
        const relayMode = relayModeSnapshot.val();
        console.log(`🎛️ ${floor}: relay_mode = "${relayMode}"`);
        if (relayMode === "auto") {
            console.log("✅ Mode is AUTO, checking device changes...");
            const changedDevices = [];
            const devices = ["fan", "light", "pump"]; // Exclude fertA, fertB in auto mode
            // Check for fertilizer state in auto mode
            if ((before === null || before === void 0 ? void 0 : before.fertilizer) !== after.fertilizer) {
                const status = after.fertilizer ? "ON" : "OFF";
                changedDevices.push({ name: "fertilizer", status: status });
                console.log(`�� Fertilizer changed: ${before === null || before === void 0 ? void 0 : before.fertilizer} -> ${after.fertilizer} (${status})`);
            }
            // Check other devices
            devices.forEach((device) => {
                const beforeValue = before ? before[device] : undefined;
                const afterValue = after[device];
                console.log(`🔍 Checking ${device}:`, {
                    before: beforeValue,
                    after: afterValue,
                    changed: beforeValue !== afterValue
                });
                if (beforeValue !== afterValue) {
                    const status = afterValue ? "ON" : "OFF";
                    changedDevices.push({ name: device, status: status });
                    console.log(`�� Device changed: ${device} -> ${status}`);
                }
            });
            console.log(`📋 Total changed devices: ${changedDevices.length}`);
            if (changedDevices.length > 0) {
                console.log("📤 Sending auto mode notification...");
                await sendDiscordNotificationAuto(floor, changedDevices);
            }
            else {
                console.log("ℹ️ No device changes detected, no notification sent");
            }
        }
        else if (relayMode === "manual") {
            console.log("✅ Mode is MANUAL, checking device changes...");
            const changedDevices = [];
            const devices = ["fan", "light", "pump"];
            // Check fertA and fertB separately in manual mode
            if ((before === null || before === void 0 ? void 0 : before.fertA) !== after.fertA) {
                const status = after.fertA ? "ON" : "OFF";
                changedDevices.push({ name: "fertA", status: status });
                console.log(`🔄 fertA changed: ${before === null || before === void 0 ? void 0 : before.fertA} -> ${after.fertA} (${status})`);
            }
            if ((before === null || before === void 0 ? void 0 : before.fertB) !== after.fertB) {
                const status = after.fertB ? "ON" : "OFF";
                changedDevices.push({ name: "fertB", status: status });
                console.log(`🔄 fertB changed: ${before === null || before === void 0 ? void 0 : before.fertB} -> ${after.fertB} (${status})`);
            }
            // Check other devices
            devices.forEach((device) => {
                const beforeValue = before ? before[device] : undefined;
                const afterValue = after[device];
                if (beforeValue !== afterValue) {
                    const status = afterValue ? "ON" : "OFF";
                    changedDevices.push({ name: device, status: status });
                    console.log(`�� Device changed: ${device} -> ${status}`);
                }
            });
            if (changedDevices.length > 0) {
                console.log("📤 Sending manual mode notification...");
                await sendDiscordNotificationManual(floor, changedDevices);
            }
        }
        else {
            console.log(`�� ${floor} is in "${relayMode}" mode - no notification sent`);
        }
        const executionTime = Date.now() - functionStart;
        console.log(`✅ Function completed in ${executionTime}ms`);
    }
    catch (error) {
        const executionTime = Date.now() - functionStart;
        console.error("❌ Function error:", {
            error: error instanceof Error ? {
                message: error.message,
                stack: error.stack
            } : String(error),
            executionTime: `${executionTime}ms`,
            floor: event.params.floor
        });
        throw error;
    }
});
/**
 * Sends Discord notification when mode changes (Webhook 1 for manual->auto, Webhook 2 for auto->manual)
 */
exports.sendNotificationOnModeChange = (0, database_1.onValueUpdated)({
    ref: "/{floor}/relay_mode",
    region: "asia-southeast1",
    timeoutSeconds: 60,
    memory: "256MiB",
}, async (event) => {
    try {
        const floor = event.params.floor;
        const beforeRaw = event.data.before.val();
        const afterRaw = event.data.after.val();
        const normalize = (v) => {
            if (typeof v === "string") {
                const s = v.trim().toLowerCase();
                if (s === "auto" || s === "manual")
                    return s;
                if (s === "1")
                    return "auto";
                if (s === "0")
                    return "manual";
            }
            if (typeof v === "number")
                return v === 1 ? "auto" : v === 0 ? "manual" : undefined;
            if (typeof v === "boolean")
                return v ? "auto" : "manual";
            return undefined;
        };
        const beforeMode = normalize(beforeRaw);
        const afterMode = normalize(afterRaw);
        if (!beforeMode || !afterMode || beforeMode === afterMode)
            return;
        const relayStatusSnapshot = await admin.database()
            .ref(`/${floor}/relay_status`).once("value");
        const relayStatus = relayStatusSnapshot.val() || {};
        const activeDevices = [];
        const devices = ["fan", "light", "pump"];
        if (afterMode === "auto") {
            if (relayStatus.fertilizer)
                activeDevices.push({ name: "fertilizer", status: "ON" });
        }
        else {
            if (relayStatus.fertA)
                activeDevices.push({ name: "fertA", status: "ON" });
            if (relayStatus.fertB)
                activeDevices.push({ name: "fertB", status: "ON" });
        }
        devices.forEach((device) => {
            if (relayStatus[device] === true) {
                activeDevices.push({ name: device, status: "ON" });
            }
        });
        // Always send notification when mode changes, even if no devices are active
        if (afterMode === "auto") {
            await sendDiscordNotificationAuto(floor, activeDevices, "Mode Changed to AUTO");
        }
        else {
            await sendDiscordNotificationManual(floor, activeDevices, "Mode Changed to MANUAL");
        }
    }
    catch (error) {
        console.error("Mode change error", error);
    }
});
/**
 * Scheduled job: checks /setting/sync/time_noti (HH:MM) every minute in Asia/Bangkok
 * and sends sensor notification for all floors when the current time matches.
 */
exports.sendSensorNotificationCron = (0, scheduler_1.onSchedule)({
    schedule: "* * * * *",
    timeZone: "Asia/Bangkok",
    region: "asia-southeast1",
    timeoutSeconds: 60,
    memory: "256MiB",
}, async () => {
    var _a;
    try {
        const timeNotiSnapshot = await admin.database()
            .ref(`/setting/sync/time_noti`).once("value");
        const timeNoti = timeNotiSnapshot.val();
        if (!timeNoti || typeof timeNoti !== "string") {
            console.log("⚠️ No time_noti setting found at root level or invalid format");
            return;
        }
        const formatter = new Intl.DateTimeFormat("en-GB", {
            hour12: false,
            timeZone: "Asia/Bangkok",
            hour: "2-digit",
            minute: "2-digit",
        });
        const currentHHMM = formatter.format(new Date());
        if (currentHHMM === timeNoti) {
            console.log(`⏰ CRON match at ${currentHHMM}, sending all floors sensor notification...`);
            await sendSensorNotificationForAllFloors();
        }
        else {
            console.log(`⏳ CRON no match. Now=${currentHHMM}, target=${timeNoti}`);
        }
    }
    catch (error) {
        console.error("❌ Cron sensor notification error:", {
            message: error.message,
            status: (_a = error.response) === null || _a === void 0 ? void 0 : _a.status,
        });
        throw error;
    }
});
/**
 * Sends Discord notification for auto mode (Webhook 1)
 */
async function sendDiscordNotificationAuto(floor, changedDevices, customTitle) {
    var _a;
    const maxRetries = 3;
    for (let attempt = 1; attempt <= maxRetries; attempt++) {
        try {
            console.log(`📡 Discord auto notification attempt ${attempt}/${maxRetries}`);
            let color;
            let icon;
            if (customTitle && customTitle.includes("Mode Changed")) {
                // For mode changes, use blue color and info icon
                color = 3447003; // Blue
                icon = "ℹ️";
            }
            else {
                // For device status changes, use green/red based on device status
                const isAnyDeviceOn = changedDevices.some((d) => d.status === "ON");
                color = isAnyDeviceOn ? 65280 : 16711680; // Green for ON, Red for OFF
                icon = isAnyDeviceOn ? "🟢" : "🔴";
            }
            const deviceName = (name) => name.charAt(0).toUpperCase() + name.slice(1);
            let description;
            if (customTitle && customTitle.includes("Mode Changed")) {
                // For mode changes, show mode change message and active devices
                if (customTitle.includes("AUTO")) {
                    description = `**Mode Changed Successfully**\n\n**Active Devices:**\n${changedDevices.length > 0 ? changedDevices.map((d) => `• ${deviceName(d.name)}: \`${d.status}\``).join("\n") : "No devices currently active"}`;
                }
                else {
                    // For manual mode, don't show active devices since they might not be relevant
                    description = `**Mode Changed Successfully**\n\n**Manual Mode Activated**`;
                }
            }
            else {
                // For regular device status changes
                description = changedDevices
                    .map((d) => `**${deviceName(d.name)}**: \`${d.status}\``)
                    .join("\n");
            }
            const payload = {
                embeds: [
                    {
                        title: customTitle ? `${icon} ${floor.toUpperCase()} ${customTitle}` : `${icon} ${floor.toUpperCase()} Auto Mode Status`,
                        description: description,
                        color: color,
                        footer: {
                            text: `🤖 Auto Mode • ${formatBangkokNow()}`,
                        },
                    },
                ],
            };
            const webhookUrl = DISCORD_WEBHOOK_AUTO.value();
            console.log("�� Using auto webhook URL:", webhookUrl.substring(0, 50) + "...");
            const response = await axios_1.default.post(webhookUrl, payload, {
                timeout: 15000,
                headers: {
                    'Content-Type': 'application/json',
                    'User-Agent': 'Firebase-Function/1.0'
                }
            });
            console.log("✅ Auto notification sent:", {
                status: response.status,
                statusText: response.statusText
            });
            return;
        }
        catch (error) {
            const isLastAttempt = attempt === maxRetries;
            console.error(`❌ Auto notification attempt ${attempt} failed:`, {
                message: error.message,
                status: (_a = error.response) === null || _a === void 0 ? void 0 : _a.status
            });
            if (!isLastAttempt) {
                const waitTime = attempt * 2000;
                console.log(`⏳ Waiting ${waitTime}ms before retry...`);
                await new Promise(resolve => setTimeout(resolve, waitTime));
            }
            if (isLastAttempt) {
                console.error(`❌ All auto notification attempts failed after ${maxRetries} tries`);
                throw error;
            }
        }
    }
}
/**
 * Sends Discord notification for manual mode (Webhook 2) - Now uses green/red for ON/OFF
 */
async function sendDiscordNotificationManual(floor, changedDevices, customTitle) {
    var _a;
    try {
        console.log("📤 Sending manual mode notification...");
        let color;
        let icon;
        if (customTitle && customTitle.includes("Mode Changed")) {
            // For mode changes, use blue color and info icon
            color = 3447003; // Blue
            icon = "ℹ️";
        }
        else {
            // For device status changes, use green/red based on device status
            const isAnyDeviceOn = changedDevices.some((d) => d.status === "ON");
            color = isAnyDeviceOn ? 65280 : 16711680; // Green for ON, Red for OFF
            icon = isAnyDeviceOn ? "🟢" : "🔴";
        }
        const deviceName = (name) => name.charAt(0).toUpperCase() + name.slice(1);
        let description;
        if (customTitle && customTitle.includes("Mode Changed")) {
            // For mode changes, show mode change message and active devices
            if (customTitle.includes("AUTO")) {
                description = `**Mode Changed Successfully**\n\n**Active Devices:**\n${changedDevices.length > 0 ? changedDevices.map((d) => `• ${deviceName(d.name)}: \`${d.status}\``).join("\n") : "No devices currently active"}`;
            }
            else {
                // For manual mode, don't show active devices since they might not be relevant
                description = `**Mode Changed Successfully**\n\n**Manual Mode Activated**`;
            }
        }
        else {
            // For regular device status changes
            description = changedDevices
                .map((d) => `**${deviceName(d.name)}**: \`${d.status}\``)
                .join("\n");
        }
        const payload = {
            embeds: [
                {
                    title: customTitle ? `${icon} ${floor.toUpperCase()} ${customTitle}` : `${icon} ${floor.toUpperCase()} Manual Mode Status`,
                    description: description,
                    color: color,
                    footer: {
                        text: `👤 Manual Mode • ${formatBangkokNow()}`,
                    },
                },
            ],
        };
        const webhookUrl = DISCORD_WEBHOOK_MANUAL.value();
        console.log("🔗 Using manual webhook URL:", webhookUrl.substring(0, 50) + "...");
        const response = await axios_1.default.post(webhookUrl, payload, {
            timeout: 15000,
            headers: {
                'Content-Type': 'application/json',
                'User-Agent': 'Firebase-Function/1.0'
            }
        });
        console.log("✅ Manual notification sent:", {
            status: response.status,
            statusText: response.statusText
        });
    }
    catch (error) {
        console.error("❌ Manual notification error:", {
            message: error.message,
            status: (_a = error.response) === null || _a === void 0 ? void 0 : _a.status
        });
        throw error;
    }
}
/**
 * Sends Discord notification for sensor values for ALL floors (Webhook 3 - any mode)
 */
async function sendSensorNotificationForAllFloors() {
    var _a;
    try {
        console.log("📤 Sending sensor notification for all floors...");
        const color = 3447003; // Blue for sensor data
        const icon = "📊";
        const sensorName = (name) => {
            const names = {
                temp: "Temperature",
                humid: "Humidity",
                wt: "Water Temperature",
                lux: "Light Intensity",
                ec: "Fertilizer Percentage",
                ph: "pH Level"
            };
            return names[name] || name.charAt(0).toUpperCase() + name.slice(1);
        };
        // Get all floors from the database
        const floorsSnapshot = await admin.database().ref("/").once("value");
        const floors = floorsSnapshot.val();
        if (!floors) {
            console.log("⚠️ No floors found in database");
            return;
        }
        let allFloorsDescription = "";
        // Process each floor
        for (const [floorKey, floorData] of Object.entries(floors)) {
            if (typeof floorData === 'object' && floorData !== null && 'sensor' in floorData) { // ✅ Changed from 'sensors' to 'sensor'
                const sensorData = floorData.sensor; // ✅ Changed from .sensors to .sensor
                if (sensorData && typeof sensorData === 'object') {
                    let floorDescription = `**${floorKey.toUpperCase()}**\n`;
                    let hasValidSensors = false;
                    // Check each sensor type
                    const sensorTypes = ['temp', 'humid', 'wt', 'lux', 'ec', 'ph'];
                    sensorTypes.forEach(sensorType => {
                        if (sensorData[sensorType] !== undefined && sensorData[sensorType] !== null) {
                            let unit = "";
                            if (sensorType === "temp" || sensorType === "wt")
                                unit = "°C";
                            else if (sensorType === "humid")
                                unit = "%";
                            else if (sensorType === "lux")
                                unit = " lux";
                            else if (sensorType === "ec")
                                unit = "%";
                            else if (sensorType === "ph")
                                unit = "";
                            floorDescription += `• ${sensorName(sensorType)}: \`${sensorData[sensorType]}${unit}\`\n`;
                            hasValidSensors = true;
                        }
                    });
                    if (hasValidSensors) {
                        allFloorsDescription += floorDescription + "\n";
                    }
                }
            }
        }
        if (allFloorsDescription.trim() === "") {
            console.log("⚠️ No valid sensor data found in any floor");
            return;
        }
        const payload = {
            embeds: [
                {
                    title: `${icon} ALL FLOORS Sensor Data`,
                    description: allFloorsDescription.trim(),
                    color: color,
                    footer: {
                        text: `📊 Sensor Monitor • ${formatBangkokNow()}`,
                    },
                },
            ],
        };
        const webhookUrl = DISCORD_WEBHOOK_SENSOR.value();
        console.log("🔗 Using sensor webhook URL:", webhookUrl.substring(0, 50) + "...");
        const response = await axios_1.default.post(webhookUrl, payload, {
            timeout: 15000,
            headers: {
                'Content-Type': 'application/json',
                'User-Agent': 'Firebase-Function/1.0'
            }
        });
        console.log("✅ Sensor notification for all floors sent:", {
            status: response.status,
            statusText: response.statusText
        });
    }
    catch (error) {
        console.error("❌ Sensor notification for all floors error:", {
            message: error.message,
            status: (_a = error.response) === null || _a === void 0 ? void 0 : _a.status
        });
        throw error;
    }
}
//# sourceMappingURL=index.js.map