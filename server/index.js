const express = require('express');
const nodemailer = require('nodemailer');
const cors = require('cors');
const dotenv = require('dotenv');
const fs = require('fs');
const bcrypt = require('bcrypt');
const mqtt = require('mqtt'); // MQTT support

dotenv.config();

const { EMAIL_USER, EMAIL_PASS, JWT_SECRET } = process.env;
if (!EMAIL_USER || !EMAIL_PASS || !JWT_SECRET) {
  console.error('Please set EMAIL_USER, EMAIL_PASS, and JWT_SECRET in your .env file');
  process.exit(1);
}

const app = express();
app.use(cors());
app.use(express.json());

const USERS_FILE = './users.json';

function loadUsers() {
  try {
    const data = fs.readFileSync(USERS_FILE);
    return JSON.parse(data);
  } catch {
    return {}; // return empty object if file doesn't exist
  }
}

function saveUsers(users) {
  fs.writeFileSync(USERS_FILE, JSON.stringify(users, null, 2));
}

const transporter = nodemailer.createTransport({
  service: 'gmail',
  auth: {
    user: EMAIL_USER,
    pass: EMAIL_PASS
  }
});

// MQTT Client
const mqttClient = mqtt.connect('wss://broker.emqx.io:8084/mqtt');

mqttClient.on('connect', () => {
  console.log('Backend connected to MQTT');
  mqttClient.subscribe('home/alerts');
});

mqttClient.on('message', (topic, message) => {
  if (topic === 'home/alerts') {
    try {
      const alert = JSON.parse(message.toString());
      const users = loadUsers();

      for (const [username, user] of Object.entries(users)) {
        if (user.email && user.emailAlertsEnabled) {
          const mailOptions = {
            from: EMAIL_USER,
            to: user.email,
            subject: `Home Alert: ${alert.type.toUpperCase()}`,
            text: `An alert of type "${alert.type}" was detected at ${new Date().toLocaleString()}.`
          };

          transporter.sendMail(mailOptions, (err, info) => {
            if (err) {
              console.error(`Error sending email to ${user.email}:`, err);
            } else {
              console.log(`Alert email sent to ${user.email}:`, info.response);
            }
          });
        }
      }
    } catch (err) {
      console.error('Invalid MQTT alert message:', err);
    }
  }
});

// User Registration
app.post('/register', async (req, res) => {
  const { username, password } = req.body;
  if (!username || !password) return res.status(400).send('Username and password are required.');

  const users = loadUsers();
  if (users[username]) return res.status(409).send('Username already exists.');

  const passwordHash = await bcrypt.hash(password, 10);
  users[username] = { passwordHash };
  saveUsers(users);

  res.send('User registered successfully.');
});

// User Login
app.post('/login', async (req, res) => {
  const { username, password } = req.body;
  if (!username || !password) return res.status(400).send('Username and password are required.');

  const users = loadUsers();
  const user = users[username];
  if (!user) return res.status(401).send('Invalid username or password.');

  const valid = await bcrypt.compare(password, user.passwordHash);
  if (!valid) return res.status(401).send('Invalid username or password.');

  res.send('Login successful.');
});

// Save user email
app.post('/save-email', (req, res) => {
  const { username, email } = req.body;
  if (!username || !email) return res.status(400).send('Username and email are required.');

  const users = loadUsers();
  const user = users[username];
  if (!user) return res.status(404).send('User not found.');

  user.email = email;
  saveUsers(users);
  res.send('Email saved successfully.');
});

// Save email alert setting
app.post('/set-email-alerts', (req, res) => {
  const { username, enabled } = req.body;
  if (!username || typeof enabled !== 'boolean') return res.status(400).send('Invalid input.');

  const users = loadUsers();
  const user = users[username];
  if (!user) return res.status(404).send('User not found.');

  user.emailAlertsEnabled = enabled;
  saveUsers(users);
  res.send('Email alert setting updated.');
});

app.get('/', (req, res) => {
  res.send('Server is running!');
});

const PORT = process.env.PORT || 3000;

app.post('/get-email', (req, res) => {
  const { username } = req.body;
  if (!username) return res.status(400).send('Username is required.');

  const users = loadUsers();
  const user = users[username];
  if (!user) return res.status(404).send('User not found.');

  res.json({ email: user.email || '', emailAlertsEnabled: !!user.emailAlertsEnabled });
});

app.listen(PORT, () => console.log(`Server running on port ${PORT}`));
