# IKOS Protocol (IKP)

## 1. Overview

IKP (IKOS Protocol) is a binary communication protocol designed for embedded systems (ESP32-based) with a strong focus on modularity, scalability, and transport independence.

The protocol is transport-agnostic:

- MQTT (current legacy transport)
- RS485 (Modbus devices)
- BLE
- Future transports

IKP is the **internal canonical representation** of all communications.

---

## 2. Message Model (Core Idea)

Every IKP message follows this structure:

CLASS → OP → TARGET → FIELD → PAYLOAD

This hierarchy is fundamental:

- CLASS defines the domain
- OP defines the action
- TARGET defines the instance
- FIELD defines the resource
- PAYLOAD defines the data

---

## 3. Frame Format

- Minimum number of bytes: 14
- Maximum number of bytes: 1038 (14 + 1024)

|SOF1|SOF2|VER|LEN|CTRL|SRC|DST|SEQ|CLASS|OP|TARGET|FIELD|DATA...|CRC16|

### Fields

| Field   | Meaning                      |
|---------|------------------------------|
| CLASS   | Domain of operation          |
| OP      | Operation type               |
| TARGET  | Instance inside the domain   |
| FIELD   | Resource within the instance |
| PAYLOAD | Data                         |

---

## Source and Destination Semantics

The `SRC` (source) and `DST` (destination) fields define the **logical origin and logical destination** of the message within the IKP system.

They are part of the **canonical message**, not just transport metadata.

### Purpose

- `SRC` identifies **who originated the intent** of the message
- `DST` identifies **the intended logical recipient**

This enables:

- traceability of actions and configuration changes
- clear attribution of decisions (who triggered what)
- consistent behavior across different transports
- message forwarding without losing origin context

---

### Logical vs Transport Routing

IKP distinguishes between:

- **transport-level delivery** (how the message reaches the next node)
- **logical destination** (`DST`)

A message may be physically delivered to an intermediate node, while the logical destination remains another entity.

Example:

- Server → ESP32 → Display  
- `DST = display` (logical)  
- ESP32 receives the frame for forwarding

---

### Forwarding Rules

- If a node **forwards a message without changing its intent**:
  - `SRC` and `DST` MUST remain unchanged

- If a node **generates a new message based on its own decision**:
  - it MUST set itself as `SRC`

---

### Design Notes

- `SRC` represents **authority / origin of intent**, not just packet sender
- `DST` represents **final logical target**, not necessarily the next hop
- These fields are independent from the underlying transport (MQTT, SPI, BLE, etc.)

---

## 4. CLASS (Domain)

Defines **what kind of entity** the message operates on.

### IKP_CLASS_SYS

Represents the **main PCB / core node**

Includes:

- System identity (IMEI, version)
- Firmware
- Configuration
- Diagnostics
- Power/battery
- Local hardware (e.g., relays on PCB, communication modules, configurable IC's)

👉 Think: “the device itself”

---

### IKP_CLASS_DEV

Represents **external devices connected to the system**

Includes:

- RS485 devices
- Sensors (ECS10, meteo, etc.)
- Relay expansions
- Any external module

👉 Think: “things connected to the device”

---

### IKP_CLASS_APP

Represents **logical systems / high-level behavior**

Includes:

- Irrigation
- Shading
- Window control
- Fertigation
- Agitation

👉 Think: “software logic that orchestrates hardware”

---

## 5. OP (Operation)

Defines **what you want to do**

|  OP  |     Meaning      |
|------|------------------|
| GET  | Read data        |
| SET  | Write value      |
| ACT  | Immediate action |
| RUN  | Start process    |
| STOP | Stop process     |
| DISC | Discover devices |
| RSP  | Response         |
| EVT  | Event            |
| TLM  | Telemetry        |

---

## 6. TARGET (Instance)

Defines **which instance inside the class** the message refers to.

### Common values

| Value |     Meaning       |
|-------|-------------------|
| 0x00  | ALL               |
| 0xFF  | SELF              |
| 1..N  | Specific instance |

---

### Target Type Resolution

The type of entity associated with a TARGET (target_kind) is not encoded in the frame.

It is resolved internally:

(CLASS, TARGET) → target_kind

This mapping must be consistent across all nodes.

FIELD semantics depend on:
CLASS + target_kind

### TARGET in SYS

| Target |                   Meaning                   |
|--------|---------------------------------------------|
| SELF   | Whole system                                |
| 1..N   | Local hardware resource (e.g., relay index) |
| ALL    | All resources                               |

Example:

- Relay 3 → TARGET=3

---

### TARGET in DEV

| Target |      Meaning       |
|--------|--------------------|
| 1..N   | External device ID |
| ALL    | All devices        |

Important rule:

👉 TARGET is ALWAYS the device, never its internal elements

Example:

- Expansion module 1 → TARGET=1
- Relay inside module → goes in PAYLOAD

---

### TARGET in APP

| Target |        Meaning       |
|--------|----------------------|
| 1..N   | Application instance |
| ALL    | All applications     |

Example:

- Irrigation zone 2 → TARGET=2

---

## 7. FIELD (Resource)

Defines **what part of the target you are accessing**

FIELD meaning depends on CLASS and target_kind (derived from TARGET)

### General idea

FIELD = resource or attribute

Examples:

- STATE
- CONFIG
- INFO
- RESET
- VALUES
- ENABLE

---

### FIELD in SYS

Examples:

- SYS_INFO → device info
- SYS_RESET → reset system
- SYS_RLY_STATE → relay state
- SYS_CFG → configuration
- SYS_FW → firmware info

---

### FIELD in DEV

Examples:

- DEV_INFO → device info
- DEV_CFG → configuration
- DEV_ENABLE → enable/disable device
- DEV_VALUES → sensor values
- DEV_RLY_STATE → relay inside expansion

---

### FIELD in APP

Examples:

- APP_STATUS → current state
- APP_CFG → parameters
- APP_CONTROL → start/stop/run

---

## 8. PAYLOAD (Data)

Contains **parameters or values**

- Typed (structs in code)
- Optional
- Depends on FIELD and OP

Examples:

Relay:
{ state = 1 }

Expansion relay:
{ relay = 3, state = 1 }

Sensor:
{ temperature = 23.5 }

---

## 9. Examples

### Local relay ON

CLASS = SYS  
OP = SET  
TARGET = 3  
FIELD = SYS_RLY_STATE  
PAYLOAD = { state=1 }

---

### Expansion relay ON

CLASS = DEV  
OP = SET  
TARGET = 1  
FIELD = DEV_RLY_STATE  
PAYLOAD = { relay=3, state=1 }

---

### System reset

CLASS = SYS  
OP = ACT  
TARGET = SELF  
FIELD = SYS_RESET  

---

### Meteo enable

CLASS = DEV  
OP = SET  
TARGET = 1  
FIELD = DEV_ENABLE  
PAYLOAD = { state=1 }

---

## 10. Key Design Rules

- CLASS defines domain
- TARGET defines instance
- FIELD defines resource
- PAYLOAD defines details

- Do NOT mix levels:
  - TARGET = device
  - payload = internal detail

- FIELD meaning depends on CLASS and target_kind (derived from TARGET)

---

## 11. Summary

IKP is a hierarchical protocol:

CLASS
 └── TARGET
      └── FIELD
           └── PAYLOAD

This structure ensures:

- clarity
- scalability
- consistency

## 12. Transport Encapsulation (SOF / CRC)

IKP defines a **logical protocol layer** that is independent of the transport.  
However, its **physical encapsulation may vary depending on the transport characteristics**.

### 12.1 Design Principle

The use of SOF (Start of Frame) and CRC is not inherent to the logical protocol, but to the **transport layer requirements**:

- SOF is used for **frame synchronization in byte streams**
- CRC is used for **data integrity verification**

---

### 12.2 Supported Encapsulation Modes

IKP supports three transport encapsulation modes:

---

#### 1. STREAM MODE (SOF + CRC)

Used for raw byte streams without inherent framing.

**Format:**

|SOF1|SOF2|HEADER|PAYLOAD|CRC16|

**Characteristics:**

- Requires SOF for synchronization
- Requires CRC for integrity
- Suitable for:
  - UART
  - RS485 (stream mode)
  - TCP raw streams

---

#### 2. PACKET MODE (NO SOF, NO CRC)

Used when the transport already provides:

- message delimitation
- reliable delivery

**Format:**

|HEADER|PAYLOAD|

**Characteristics:**

- No SOF needed
- No CRC needed
- Relies on transport reliability

**Suitable for:**

- MQTT
- High-level message-based protocols

---

#### 3. PACKET + CRC MODE (NO SOF, WITH CRC)

Used when:

- transport provides framing
- but additional integrity is required

**Format:**
|HEADER|PAYLOAD|CRC|

**Characteristics:**

- No SOF (framing already exists)
- CRC adds integrity validation
- Good balance between efficiency and robustness

**Suitable for:**

- SPI communication between MCUs
- Internal high-speed buses
- Systems where silent corruption must be detected

---

### 12.3 Current System Usage

| Transport |               Mode              |
|-----------|---------------------------------|
| MQTT      | PACKET (no SOF, no CRC)         |
| SPI       | PACKET + CRC (no SOF, with CRC) |
| RS485     | STREAM (SOF + CRC)              |

---

### 12.4 Important Rules

- SOF and CRC are **transport-level features**, not part of the logical IKP header
- The logical structure (`CLASS`, `OP`, `TARGET`, `FIELD`, `PAYLOAD`) is always preserved
- Encapsulation must be consistent per transport
- Do not mix modes within the same transport

---

### 12.5 Summary

|     Mode     | SOF | CRC |   Use Case   |
|--------------|-----|-----|--------------|
| STREAM       | Yes | Yes | UART / RS485 |
| PACKET       | No  | No  |     MQTT     |
| PACKET + CRC | No  | Yes |     SPI      |
